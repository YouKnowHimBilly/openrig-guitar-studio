#pragma once

#include "Biquad.h"
#include "TubeAmp.h"
#include <NAM/dsp.h>
#include <NAM/get_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

namespace openrig::dsp {

// Real-time Neural Amp Modeler (.nam) capture engine wrapping sdatkinson/NeuralAmpModelerCore.
// - Parses & prewarms .nam captures off the audio thread.
// - Swaps active model with minimal SpinLock contention (non-blocking tryEnter on audio thread).
// - Automatically resamples when host sample rate differs from the capture's training sample rate.
// - Normalizes capture loudness to -18 dB target (matching official NAM plugin behavior).
// - Keeps Amplifier Gain (input drive), Bright, Bass/Mid/Treble/Presence (post EQ), and Master active.
class NamAmp {
public:
    void prepare(double sr, int maxBlock)
    {
        hostSampleRate = std::max(1000.0, sr);
        maxBlockSize = std::max(64, maxBlock);

        // Pre-allocate scratch buffers (generous headroom for up/down resampling)
        const size_t scratchCap = static_cast<size_t>(maxBlockSize) * 8 + 128;
        namInBuf.assign(scratchCap, 0.0);
        namOutBuf.assign(scratchCap, 0.0);
        resampFloatIn.assign(scratchCap, 0.0f);
        resampFloatOut.assign(scratchCap, 0.0f);

        dcOut.prepare(hostSampleRate);
        inResampler.reset();
        outResampler.reset();
        updateEq(TubeAmp::Settings{}, true);

        // Re-prepare currently loaded model if sample rate or block size changed
        juce::String pathToReload;
        {
            const juce::SpinLock::ScopedLockType lock(modelLock);
            if (activeModel != nullptr && loadedPath.isNotEmpty())
                pathToReload = loadedPath;
        }
        if (pathToReload.isNotEmpty())
            loadNamFile(juce::File(pathToReload));
    }

    void reset()
    {
        inResampler.reset();
        outResampler.reset();
        brightFilter.reset();
        bassFilter.reset();
        midFilter.reset();
        trebleFilter.reset();
        presenceFilter.reset();
        dcOut.reset();
    }

    // Call from message thread (or prepare). Never blocks audio thread during file parse / prewarm.
    bool loadNamFile(const juce::File& file)
    {
        if (!file.existsAsFile())
            return false;

        try
        {
            auto newModel = nam::get_dsp(std::filesystem::path(file.getFullPathName().toStdString()));
            if (!newModel)
                return false;

            const double expectedSr = newModel->GetExpectedSampleRate();
            const bool arbitrarySr = newModel->SupportsArbitrarySampleRate();
            const double runSr = (arbitrarySr || expectedSr <= 0.0) ? hostSampleRate : expectedSr;
            const int runMaxBlock = std::max(512, static_cast<int>(std::ceil(static_cast<double>(maxBlockSize) * (runSr / hostSampleRate))) + 64);

            newModel->Reset(runSr, runMaxBlock);

            float normGain = 1.0f;
            if (newModel->HasLoudness())
            {
                const double loudnessDb = newModel->GetLoudness();
                const double deltaDb = std::clamp(-18.0 - loudnessDb, -18.0, 18.0);
                normGain = static_cast<float>(std::pow(10.0, deltaDb / 20.0));
            }

            {
                const juce::SpinLock::ScopedLockType lock(modelLock);
                activeModel = std::move(newModel);
                modelSampleRate = runSr;
                needsResampling = (!arbitrarySr && expectedSr > 0.0 && std::abs(expectedSr - hostSampleRate) > 1.0);
                loudnessNormGain = normGain;
                loadedPath = file.getFullPathName();
                loadedName = file.getFileNameWithoutExtension();
                inResampler.reset();
                outResampler.reset();
                namLoaded.store(true, std::memory_order_release);
            }
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    void clearNam()
    {
        const juce::SpinLock::ScopedLockType lock(modelLock);
        activeModel.reset();
        loadedPath.clear();
        loadedName.clear();
        loudnessNormGain = 1.0f;
        needsResampling = false;
        namLoaded.store(false, std::memory_order_release);
    }

    bool isLoaded() const noexcept { return namLoaded.load(std::memory_order_acquire); }

    juce::String getLoadedName() const
    {
        const juce::SpinLock::ScopedLockType lock(modelLock);
        return loadedName;
    }

    juce::String getLoadedPath() const
    {
        const juce::SpinLock::ScopedLockType lock(modelLock);
        return loadedPath;
    }

    // Audio-thread processing: returns true if a NAM model processed the buffer
    bool processMono(float* samples, int numSamples, const TubeAmp::Settings& s)
    {
        if (!namLoaded.load(std::memory_order_acquire) || numSamples <= 0)
            return false;

        if (!s.enabled)
            return true; // Amp bypassed

        const juce::SpinLock::ScopedTryLockType tryLock(modelLock);
        if (!tryLock.isLocked() || activeModel == nullptr)
            return false;

        updateEq(s, false);

        // Gain knob (0..10, 5.0 = 0 dB unity) drives NAM input level (-12 to +12 dB)
        const float inDriveGain = std::pow(10.0f, ((std::clamp(s.gain, 0.0f, 10.0f) - 5.0f) * 2.4f) / 20.0f);
        // Master knob (0..10, 6.0 = 0 dB unity) controls NAM output level (-18 to +12 dB)
        const float outMasterGain = std::pow(10.0f, ((std::clamp(s.master, 0.0f, 10.0f) - 6.0f) * 3.0f) / 20.0f);

        const size_t n = static_cast<size_t>(numSamples);
        if (!needsResampling)
        {
            if (n > namInBuf.size())
                return true;

            for (size_t i = 0; i < n; ++i)
            {
                float x = samples[i] * inDriveGain;
                if (s.bright)
                    x = brightFilter.process(x);
                namInBuf[i] = static_cast<double>(x);
            }

            NAM_SAMPLE* inPtrs[1]  = { namInBuf.data() };
            NAM_SAMPLE* outPtrs[1] = { namOutBuf.data() };
            activeModel->process(inPtrs, outPtrs, numSamples);

            for (size_t i = 0; i < n; ++i)
            {
                float y = static_cast<float>(namOutBuf[i]) * loudnessNormGain;
                if (!std::isfinite(y))
                    y = 0.0f;
                y = dcOut.process(y);
                y = bassFilter.process(y);
                y = midFilter.process(y);
                y = trebleFilter.process(y);
                y = presenceFilter.process(y);
                samples[i] = y * outMasterGain;
            }
        }
        else
        {
            // Resample host -> modelSampleRate -> NAM -> hostSampleRate
            const double upRatio = hostSampleRate / modelSampleRate;
            const int modelFrames = std::clamp(
                static_cast<int>(std::lround(static_cast<double>(numSamples) * (modelSampleRate / hostSampleRate))),
                1,
                static_cast<int>(namInBuf.size()) - 1);

            if (n > resampFloatIn.size())
                return true;

            for (size_t i = 0; i < n; ++i)
            {
                float x = samples[i] * inDriveGain;
                if (s.bright)
                    x = brightFilter.process(x);
                resampFloatIn[i] = x;
            }

            inResampler.process(upRatio, resampFloatIn.data(), resampFloatOut.data(), modelFrames, numSamples, 0);

            for (int i = 0; i < modelFrames; ++i)
                namInBuf[static_cast<size_t>(i)] = static_cast<double>(resampFloatOut[static_cast<size_t>(i)]);

            NAM_SAMPLE* inPtrs[1]  = { namInBuf.data() };
            NAM_SAMPLE* outPtrs[1] = { namOutBuf.data() };
            activeModel->process(inPtrs, outPtrs, modelFrames);

            for (int i = 0; i < modelFrames; ++i)
            {
                float y = static_cast<float>(namOutBuf[static_cast<size_t>(i)]) * loudnessNormGain;
                resampFloatOut[static_cast<size_t>(i)] = std::isfinite(y) ? y : 0.0f;
            }

            const double downRatio = modelSampleRate / hostSampleRate;
            outResampler.process(downRatio, resampFloatOut.data(), resampFloatIn.data(), numSamples, modelFrames, 0);

            for (size_t i = 0; i < n; ++i)
            {
                float y = dcOut.process(resampFloatIn[i]);
                y = bassFilter.process(y);
                y = midFilter.process(y);
                y = trebleFilter.process(y);
                y = presenceFilter.process(y);
                samples[i] = y * outMasterGain;
            }
        }

        return true;
    }

private:
    void updateEq(const TubeAmp::Settings& s, bool force) noexcept
    {
        const bool changed = force
            || std::abs(s.bass - lastEq.bass) > 0.02f
            || std::abs(s.mid - lastEq.mid) > 0.02f
            || std::abs(s.treble - lastEq.treble) > 0.02f
            || std::abs(s.presence - lastEq.presence) > 0.02f;

        if (!changed)
            return;

        lastEq = s;
        brightFilter.setHighShelf(hostSampleRate, 2400.0, 0.75, 3.2);
        bassFilter.setLowShelf(hostSampleRate, 115.0, 0.85, (s.bass - 5.0) * 2.0);
        midFilter.setPeaking(hostSampleRate, 780.0, 0.85, (s.mid - 5.0) * 2.2);
        trebleFilter.setHighShelf(hostSampleRate, 2700.0, 0.80, (s.treble - 5.0) * 2.0);
        presenceFilter.setHighShelf(hostSampleRate, 4400.0, 0.75, (s.presence - 5.0) * 1.8);
    }

    mutable juce::SpinLock modelLock;
    std::unique_ptr<nam::DSP> activeModel;
    std::atomic<bool> namLoaded { false };

    double hostSampleRate = 48000.0;
    double modelSampleRate = 48000.0;
    int maxBlockSize = 512;
    bool needsResampling = false;
    float loudnessNormGain = 1.0f;

    juce::String loadedPath;
    juce::String loadedName;

    std::vector<NAM_SAMPLE> namInBuf;
    std::vector<NAM_SAMPLE> namOutBuf;
    std::vector<float> resampFloatIn;
    std::vector<float> resampFloatOut;
    juce::LagrangeInterpolator inResampler;
    juce::LagrangeInterpolator outResampler;

    TubeAmp::Settings lastEq{};
    Biquad brightFilter, bassFilter, midFilter, trebleFilter, presenceFilter;
    DcBlocker dcOut;
};

} // namespace openrig::dsp
