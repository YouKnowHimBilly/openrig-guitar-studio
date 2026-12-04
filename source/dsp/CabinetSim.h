#pragma once

#include "Biquad.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>

namespace openrig::dsp {

// Cabinet & Microphone simulator with:
// - 8 procedurally modeled acoustic speaker+mic impulse responses
// - Custom user .wav / .aif / .flac IR file loader
// - Smooth On-Axis / Off-Axis mic tone control, Low Cut, High Cut, and stereo studio room ambience
class CabinetSim {
public:
    static constexpr int kNumBuiltInCabs = 8;

    struct Settings {
        bool enabled = true;
        int model = 0;        // 0..7
        float micPos = 25.0f; // 0 (bright on-axis) .. 100 (warm off-axis)
        float lowCut = 65.0f;
        float highCut = 9500.0f;
        float roomPct = 14.0f;
    };

    void prepare(double sr, int maxBlockSize)
    {
        sampleRate = std::max(1000.0, sr);
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
        spec.numChannels = 2;

        convolution.prepare(spec);
        roomReverb.prepare(spec);

        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.32f;
        rp.damping = 0.55f;
        rp.wetLevel = 1.0f;
        rp.dryLevel = 0.0f;
        rp.width = 0.9f;
        rp.freezeMode = 0.0f;
        roomReverb.setParameters(rp);

        roomBuffer.setSize(2, std::max(1, maxBlockSize));

        updateFilters(Settings{}, true);
        if (!usingCustomIr.load(std::memory_order_acquire))
            loadBuiltInIr(std::clamp(activeModel.load(std::memory_order_acquire), 0, kNumBuiltInCabs - 1));

        reset();
    }

    void reset()
    {
        convolution.reset();
        roomReverb.reset();
        for (int ch = 0; ch < 2; ++ch)
        {
            lowCutFilter[ch].reset();
            highCutFilter[ch].reset();
            micAxisFilter[ch].reset();
            micBodyFilter[ch].reset();
        }
    }

    void syncModelIfNeeded(int requestedModel)
    {
        if (usingCustomIr.load(std::memory_order_acquire))
            return;

        requestedModel = std::clamp(requestedModel, 0, kNumBuiltInCabs - 1);
        if (requestedModel != activeModel.load(std::memory_order_acquire))
            loadBuiltInIr(requestedModel);
    }

    bool loadCustomIrFile(const juce::File& file)
    {
        if (!file.existsAsFile())
            return false;

        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
        if (reader == nullptr || reader->lengthInSamples <= 0)
            return false;

        const int maxSamples = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples, static_cast<juce::int64>(reader->sampleRate * 2.0)));
        juce::AudioBuffer<float> irBuf(static_cast<int>(std::clamp<unsigned int>(reader->numChannels, 1u, 2u)), maxSamples);
        reader->read(&irBuf, 0, maxSamples, 0, true, true);

        convolution.loadImpulseResponse(
            std::move(irBuf),
            reader->sampleRate,
            juce::dsp::Convolution::Stereo::yes,
            juce::dsp::Convolution::Trim::yes,
            juce::dsp::Convolution::Normalise::yes
        );

        customIrName = file.getFileNameWithoutExtension();
        usingCustomIr.store(true, std::memory_order_release);
        return true;
    }

    void clearCustomIr(int modelToRestore)
    {
        usingCustomIr.store(false, std::memory_order_release);
        customIrName.clear();
        loadBuiltInIr(std::clamp(modelToRestore, 0, kNumBuiltInCabs - 1));
    }

    bool isUsingCustomIr() const noexcept { return usingCustomIr.load(std::memory_order_acquire); }
    juce::String getCustomIrName() const { return customIrName; }

    void processStereo(juce::AudioBuffer<float>& stereoBuf, int numSamples, const Settings& s)
    {
        if (!s.enabled || numSamples <= 0)
            return;

        updateFilters(s, false);

        juce::dsp::AudioBlock<float> block(stereoBuf.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
        juce::dsp::ProcessContextReplacing<float> ctx(block);
        convolution.process(ctx);

        for (int ch = 0; ch < 2; ++ch)
        {
            auto* data = stereoBuf.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i];
                x = micAxisFilter[ch].process(x);
                x = micBodyFilter[ch].process(x);
                x = lowCutFilter[ch].process(x);
                x = highCutFilter[ch].process(x);
                data[i] = x;
            }
        }

        const float roomWet = std::clamp(s.roomPct, 0.0f, 100.0f) * 0.0028f;
        if (roomWet > 0.0005f)
        {
            if (roomBuffer.getNumSamples() < numSamples)
                roomBuffer.setSize(2, numSamples, false, false, true);

            for (int ch = 0; ch < 2; ++ch)
                roomBuffer.copyFrom(ch, 0, stereoBuf, ch, 0, numSamples);

            juce::dsp::AudioBlock<float> rBlock(roomBuffer.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
            juce::dsp::ProcessContextReplacing<float> rCtx(rBlock);
            roomReverb.process(rCtx);

            for (int ch = 0; ch < 2; ++ch)
                stereoBuf.addFrom(ch, 0, roomBuffer, ch, 0, numSamples, roomWet);
        }
    }

private:
    juce::AudioBuffer<float> synthesizeCabIr(int model, double sr) const
    {
        constexpr int kIrLen = 1024;
        juce::AudioBuffer<float> ir(2, kIrLen);
        ir.clear();

        if (model == 7) // Studio Direct
        {
            ir.setSample(0, 0, 1.0f);
            ir.setSample(1, 0, 1.0f);
            Biquad gentleLpL, gentleLpR;
            gentleLpL.setLowPass(sr, 15500.0, 0.707);
            gentleLpR.setLowPass(sr, 15500.0, 0.707);
            for (int i = 0; i < kIrLen; ++i)
            {
                ir.setSample(0, i, gentleLpL.process(ir.getSample(0, i)));
                ir.setSample(1, i, gentleLpR.process(ir.getSample(1, i)));
            }
            return ir;
        }

        struct CabProfile {
            double hpFreq, lpFreq, lpQ;
            double lowResFreq, lowResDb, lowResQ;
            double midDipFreq, midDipDb, midDipQ;
            double conePeakFreq, conePeakDb, conePeakQ;
            double notchFreq, notchDb, notchQ;
            float refl1Ms, refl1Gain;
            float refl2Ms, refl2Gain;
        };

        static constexpr std::array<CabProfile, 7> kProfiles {{
            // 0: 1x12 Open Vintage (warm resonant combo)
            { 72.0, 4900.0, 0.85,  105.0, 5.5, 1.8,  440.0, -3.5, 1.1,  2350.0, 4.2, 1.4,  3800.0, -5.0, 2.5,  1.8f, 0.14f, 4.1f, -0.09f },
            // 1: 1x12 Boutique EVM (high-wattage tight, bold vocal mids for ODS/fusion)
            { 68.0, 5500.0, 0.78,   98.0, 4.6, 1.6,  500.0, -1.5, 0.9,  1850.0, 4.8, 1.3,  3900.0, -4.0, 2.2,  1.6f, 0.11f, 3.8f, -0.07f },
            // 2: 2x12 British Blue (chimey Alnico top end)
            { 82.0, 5600.0, 0.80,  118.0, 4.2, 1.6,  520.0, -2.5, 1.0,  2900.0, 5.4, 1.5,  4400.0, -4.5, 2.4,  2.1f, 0.13f, 4.8f,  0.08f },
            // 3: 2x12 Stage Twin (wide crisp clean/surf projection)
            { 64.0, 6100.0, 0.76,   94.0, 4.8, 1.5,  430.0, -3.8, 1.1,  2700.0, 3.8, 1.3,  4600.0, -4.2, 2.3,  2.0f, 0.14f, 4.5f, -0.08f },
            // 4: 4x10 Tweed Combo (snappy punchy mids)
            { 88.0, 5200.0, 0.78,  132.0, 4.8, 1.7,  380.0, -2.0, 1.0,  1950.0, 4.6, 1.3,  3500.0, -5.5, 2.6,  1.5f, 0.16f, 3.6f, -0.10f },
            // 5: 4x12 Classic Green (woody closed-back rock)
            { 76.0, 4600.0, 0.92,   96.0, 6.2, 2.1,  480.0, -4.2, 1.2,  2150.0, 5.2, 1.5,  3300.0, -6.0, 2.8,  2.4f, 0.12f, 5.5f, -0.07f },
            // 6: 4x12 Modern V30 (tight sub, biting upper mids)
            { 84.0, 5400.0, 0.95,   92.0, 5.8, 2.2,  410.0, -5.5, 1.3,  2650.0, 6.5, 1.7,  4100.0, -6.5, 3.0,  2.0f, 0.10f, 4.9f, -0.06f },
        }};

        const auto& prof = kProfiles[static_cast<size_t>(std::clamp(model, 0, 6))];

        for (int ch = 0; ch < 2; ++ch)
        {
            const double chShift = (ch == 0) ? 1.0 : 1.035;

            Biquad hp, lp1, lp2, lowRes, midDip, conePeak, notch;
            hp.setHighPass(sr, prof.hpFreq, 0.85);
            lp1.setLowPass(sr, prof.lpFreq * chShift, prof.lpQ);
            lp2.setLowPass(sr, (prof.lpFreq * 1.28) / chShift, 0.75);
            lowRes.setPeaking(sr, prof.lowResFreq, prof.lowResQ, prof.lowResDb);
            midDip.setPeaking(sr, prof.midDipFreq * chShift, prof.midDipQ, prof.midDipDb);
            conePeak.setPeaking(sr, prof.conePeakFreq / chShift, prof.conePeakQ, prof.conePeakDb);
            notch.setPeaking(sr, prof.notchFreq * chShift, prof.notchQ, prof.notchDb);

            const int d1 = std::clamp(static_cast<int>(sr * (prof.refl1Ms + (ch == 1 ? 0.25f : 0.0f)) * 0.001), 4, kIrLen - 1);
            const int d2 = std::clamp(static_cast<int>(sr * (prof.refl2Ms + (ch == 1 ? 0.40f : 0.0f)) * 0.001), 8, kIrLen - 1);

            for (int i = 0; i < kIrLen; ++i)
            {
                float imp = (i == 0) ? 1.0f : 0.0f;
                if (i == d1) imp += prof.refl1Gain;
                if (i == d2) imp += prof.refl2Gain;

                float y = hp.process(imp);
                y = lowRes.process(y);
                y = midDip.process(y);
                y = conePeak.process(y);
                y = notch.process(y);
                y = lp1.process(y);
                y = lp2.process(y);

                if (i > kIrLen - 96)
                {
                    const float t = static_cast<float>(kIrLen - 1 - i) / 96.0f;
                    y *= t * t;
                }
                ir.setSample(ch, i, y);
            }
        }

        return ir;
    }

    void loadBuiltInIr(int model)
    {
        auto irBuf = synthesizeCabIr(model, sampleRate);
        convolution.loadImpulseResponse(
            std::move(irBuf),
            sampleRate,
            juce::dsp::Convolution::Stereo::yes,
            juce::dsp::Convolution::Trim::no,
            juce::dsp::Convolution::Normalise::yes
        );
        activeModel.store(model, std::memory_order_release);
    }

    void updateFilters(const Settings& s, bool force) noexcept
    {
        const bool changed = force
            || std::abs(s.micPos - last.micPos) > 0.1f
            || std::abs(s.lowCut - last.lowCut) > 0.5f
            || std::abs(s.highCut - last.highCut) > 5.0f;

        if (!changed)
            return;

        last = s;
        const double offAxis = std::clamp(static_cast<double>(s.micPos), 0.0, 100.0) * 0.01;
        const double axisShelfDb = 2.0 - offAxis * 7.5;
        const double bodyDb = (offAxis - 0.3) * 3.0;

        for (int ch = 0; ch < 2; ++ch)
        {
            micAxisFilter[ch].setHighShelf(sampleRate, 2600.0, 0.75, axisShelfDb);
            micBodyFilter[ch].setPeaking(sampleRate, 240.0, 0.9, bodyDb);
            lowCutFilter[ch].setHighPass(sampleRate, s.lowCut, 0.707);
            highCutFilter[ch].setLowPass(sampleRate, s.highCut, 0.707);
        }
    }

    double sampleRate = 48000.0;
    juce::dsp::Convolution convolution;
    juce::dsp::Reverb roomReverb;
    juce::AudioBuffer<float> roomBuffer;

    std::atomic<int> activeModel { 0 };
    std::atomic<bool> usingCustomIr { false };
    juce::String customIrName;

    Settings last{};
    Biquad lowCutFilter[2], highCutFilter[2], micAxisFilter[2], micBodyFilter[2];
};

} // namespace openrig::dsp
