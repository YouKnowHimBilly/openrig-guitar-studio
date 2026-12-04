#pragma once

#include "CabinetSim.h"
#include "ChromaticTuner.h"
#include "NamAmp.h"
#include "NoiseGate.h"
#include "PostFxRack.h"
#include "PreFxPedals.h"
#include "TubeAmp.h"
#include <juce_dsp/juce_dsp.h>
#include <atomic>

namespace openrig::dsp {

struct RigParameters {
    // Input & Gate
    float inputTrimDb = 0.0f;
    bool gatePower = true;
    float gateThresholdDb = -58.0f;

    // Pre-FX 1
    bool compPower = false;
    int compMode = 0;
    float compSustain = 45.0f;
    float compLevelDb = 2.0f;

    // Pre-FX 2
    bool drivePower = false;
    int driveType = 0;
    float driveGain = 45.0f;
    float driveTone = 55.0f;
    float driveLevelDb = 0.0f;

    // Amp
    TubeAmp::Settings amp;

    // Cab
    CabinetSim::Settings cab;

    // Post-FX
    ModulationRack::Settings mod;
    StereoDelayRack::Settings delay;
    StereoReverbRack::Settings reverb;

    // Output
    float outputLevelDb = 0.0f;
    bool limiterPower = true;
};

class GuitarRigEngine {
public:
    void prepare(double sr, int maxBlockSize)
    {
        sampleRate = std::max(1000.0, sr);
        const int block = std::max(1, maxBlockSize);

        gate.prepare(sampleRate);
        tuner.prepare(sampleRate);
        comp.prepare(sampleRate);
        drive.prepare(sampleRate);
        amp.prepare(sampleRate, block);
        namAmp.prepare(sampleRate, block);
        cab.prepare(sampleRate, block);
        mod.prepare(sampleRate, block);
        delay.prepare(sampleRate);
        reverb.prepare(sampleRate, block);

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32>(block);
        spec.numChannels = 2;
        limiter.prepare(spec);
        limiter.setThreshold(-0.3f);
        limiter.setRelease(40.0f);

        monoWork.setSize(1, block);
        stereoWork.setSize(2, block);

        smoothedInputGain.reset(sampleRate, 0.015);
        smoothedOutputGain.reset(sampleRate, 0.015);
        reset();
    }

    void reset()
    {
        gate.reset();
        comp.reset();
        drive.reset();
        amp.reset();
        namAmp.reset();
        cab.reset();
        mod.reset();
        delay.reset();
        reverb.reset();
        limiter.reset();
        inputPeak.store(0.0f, std::memory_order_relaxed);
        outputPeakL.store(0.0f, std::memory_order_relaxed);
        outputPeakR.store(0.0f, std::memory_order_relaxed);
        gateGainMeter.store(1.0f, std::memory_order_relaxed);
        compGrDbMeter.store(0.0f, std::memory_order_relaxed);
    }

    float getLatencyInSamples() const noexcept
    {
        return amp.getLatencyInSamples();
    }

    void process(juce::AudioBuffer<float>& ioBuffer, const RigParameters& p)
    {
        const int numSamples = ioBuffer.getNumSamples();
        const int numChannels = ioBuffer.getNumChannels();
        if (numSamples <= 0 || numChannels <= 0)
            return;

        if (monoWork.getNumSamples() < numSamples)
            monoWork.setSize(1, numSamples, false, false, true);
        if (stereoWork.getNumSamples() < numSamples)
            stereoWork.setSize(2, numSamples, false, false, true);

        smoothedInputGain.setTargetValue(juce::Decibels::decibelsToGain(p.inputTrimDb));
        smoothedOutputGain.setTargetValue(juce::Decibels::decibelsToGain(p.outputLevelDb));

        drive.updateParameters(p.driveType, p.driveTone);

        auto* mono = monoWork.getWritePointer(0);
        const float* inL = ioBuffer.getReadPointer(0);
        const float* inR = (numChannels > 1) ? ioBuffer.getReadPointer(1) : nullptr;

        float inPk = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            float s = (inR != nullptr) ? 0.5f * (inL[i] + inR[i]) : inL[i];
            if (!std::isfinite(s))
                s = 0.0f;

            s *= smoothedInputGain.getNextValue();
            inPk = std::max(inPk, std::abs(s));

            // Feed chromatic tuner right after input trim
            tuner.pushSample(s);

            // Noise gate -> Pre-FX 1 (Comp/Boost) -> Pre-FX 2 (Drive/Fuzz)
            s = gate.processSample(s, p.gatePower, p.gateThresholdDb);
            s = comp.processSample(s, p.compPower, p.compMode, p.compSustain, p.compLevelDb);
            s = drive.processSample(s, p.drivePower, p.driveType, p.driveGain, p.driveLevelDb);

            mono[i] = s;
        }

        // Amplifier stage: Neural Amp Modeler (.nam) capture if loaded, otherwise built-in 4x oversampled TubeAmp
        if (!namAmp.processMono(mono, numSamples, p.amp))
            amp.processMono(mono, numSamples, p.amp);

        // Expand to stereo for Cabinet + Mic + Stereo Post-FX
        stereoWork.copyFrom(0, 0, mono, numSamples);
        stereoWork.copyFrom(1, 0, mono, numSamples);

        cab.processStereo(stereoWork, numSamples, p.cab);
        mod.processStereo(stereoWork, numSamples, p.mod);
        delay.processStereo(stereoWork, numSamples, p.delay);
        reverb.processStereo(stereoWork, numSamples, p.reverb);

        // Output Level
        auto* outL = stereoWork.getWritePointer(0);
        auto* outR = stereoWork.getWritePointer(1);
        for (int i = 0; i < numSamples; ++i)
        {
            const float g = smoothedOutputGain.getNextValue();
            outL[i] *= g;
            outR[i] *= g;
        }

        // Optional output limiter + final finite guard
        if (p.limiterPower)
        {
            juce::dsp::AudioBlock<float> limBlock(stereoWork.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
            juce::dsp::ProcessContextReplacing<float> limCtx(limBlock);
            limiter.process(limCtx);
        }

        float pkL = 0.0f, pkR = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            float l = std::isfinite(outL[i]) ? std::clamp(outL[i], -4.0f, 4.0f) : 0.0f;
            float r = std::isfinite(outR[i]) ? std::clamp(outR[i], -4.0f, 4.0f) : 0.0f;
            outL[i] = l;
            outR[i] = r;
            pkL = std::max(pkL, std::abs(l));
            pkR = std::max(pkR, std::abs(r));
        }

        if (numChannels == 1)
        {
            auto* dst = ioBuffer.getWritePointer(0);
            for (int i = 0; i < numSamples; ++i)
                dst[i] = 0.5f * (outL[i] + outR[i]);
        }
        else
        {
            ioBuffer.copyFrom(0, 0, outL, numSamples);
            ioBuffer.copyFrom(1, 0, outR, numSamples);
            for (int ch = 2; ch < numChannels; ++ch)
                ioBuffer.clear(ch, 0, numSamples);
        }

        // Smooth decay on meters
        auto updatePeak = [](std::atomic<float>& atom, float val) {
            const float prev = atom.load(std::memory_order_relaxed);
            atom.store(std::max(val, prev * 0.85f), std::memory_order_relaxed);
        };
        updatePeak(inputPeak, inPk);
        updatePeak(outputPeakL, pkL);
        updatePeak(outputPeakR, pkR);
        gateGainMeter.store(gate.getCurrentGain(), std::memory_order_relaxed);
        compGrDbMeter.store(comp.getGainReductionDb(), std::memory_order_relaxed);
    }

    CabinetSim& getCabinetSim() noexcept { return cab; }
    const CabinetSim& getCabinetSim() const noexcept { return cab; }
    NamAmp& getNamAmp() noexcept { return namAmp; }
    const NamAmp& getNamAmp() const noexcept { return namAmp; }
    ChromaticTuner& getTuner() noexcept { return tuner; }

    float getInputPeak() const noexcept { return inputPeak.load(std::memory_order_relaxed); }
    float getOutputPeakL() const noexcept { return outputPeakL.load(std::memory_order_relaxed); }
    float getOutputPeakR() const noexcept { return outputPeakR.load(std::memory_order_relaxed); }
    float getGateGain() const noexcept { return gateGainMeter.load(std::memory_order_relaxed); }
    float getCompGrDb() const noexcept { return compGrDbMeter.load(std::memory_order_relaxed); }

private:
    double sampleRate = 48000.0;
    NoiseGate gate;
    ChromaticTuner tuner;
    CompressorPedal comp;
    DrivePedal drive;
    TubeAmp amp;
    NamAmp namAmp;
    CabinetSim cab;
    ModulationRack mod;
    StereoDelayRack delay;
    StereoReverbRack reverb;
    juce::dsp::Limiter<float> limiter;

    juce::AudioBuffer<float> monoWork;
    juce::AudioBuffer<float> stereoWork;
    juce::SmoothedValue<float> smoothedInputGain;
    juce::SmoothedValue<float> smoothedOutputGain;

    std::atomic<float> inputPeak { 0.0f };
    std::atomic<float> outputPeakL { 0.0f };
    std::atomic<float> outputPeakR { 0.0f };
    std::atomic<float> gateGainMeter { 1.0f };
    std::atomic<float> compGrDbMeter { 0.0f };
};

} // namespace openrig::dsp
