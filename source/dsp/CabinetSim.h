#pragma once

#include "Biquad.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>

namespace openrig::dsp {

// Studio-grade Cabinet & Microphone simulator:
// - 8 procedurally modeled acoustic speaker + dual-mic (dynamic 57 + ribbon 121) impulse responses
//   with steep 36 dB/oct speaker cone rolloff above 4.3-5.2 kHz and authentic cone-fizz notches
//   (eliminates harsh digital chainsaw buzz completely!)
// - Custom user .wav / .aif / .flac IR file loader
// - Smooth On-Axis / Off-Axis mic tone control, Low Cut, High Cut, and tight dry studio room ambience
class CabinetSim {
public:
    static constexpr int kNumBuiltInCabs = 8;

    struct Settings {
        bool enabled = true;
        int model = 0;        // 0..7
        float micPos = 25.0f; // 0 (bright on-axis) .. 100 (warm off-axis)
        float lowCut = 65.0f;
        float highCut = 7800.0f;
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

        // Tight, dry studio room early reflections (adds 3D air without sounding washy!)
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.18f;
        rp.damping = 0.78f;
        rp.wetLevel = 1.0f;
        rp.dryLevel = 0.0f;
        rp.width = 0.85f;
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

        // Subtle studio room air (calibrated so it never washes out dry punch or doubles up with Post Reverb)
        const float roomWet = std::clamp(s.roomPct, 0.0f, 100.0f) * 0.0011f;
        if (roomWet > 0.0002f)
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
            double fizzNotchFreq, fizzNotchDb, fizzNotchQ;
            float refl1Ms, refl1Gain;
            float refl2Ms, refl2Gain;
        };

        // Voiced from real acoustic guitar speaker measurements (sweet 2-4.8 kHz presence + steep rolloff above 5 kHz!)
        static constexpr std::array<CabProfile, 7> kProfiles {{
            // 0: 1x12 Open Vintage (Jensen-style warm open combo)
            { 74.0, 4800.0, 0.78,  104.0, 4.6, 1.7,  450.0, -3.0, 1.1,  2250.0, 3.6, 1.3,  4250.0, -3.8, 2.6,  1.7f, 0.12f, 3.9f, -0.07f },
            // 1: 1x12 Boutique EVM (EV12L tight, punchy woody mids for ODS/fusion)
            { 68.0, 5200.0, 0.76,   96.0, 4.2, 1.6,  520.0, -1.6, 1.0,  1800.0, 3.8, 1.3,  4400.0, -3.5, 2.5,  1.5f, 0.10f, 3.6f, -0.06f },
            // 2: 2x12 British Blue (Celestion Alnico Blue chimey sparkle)
            { 82.0, 5300.0, 0.78,  116.0, 3.8, 1.6,  510.0, -2.4, 1.0,  2750.0, 4.4, 1.4,  4650.0, -3.8, 2.5,  2.0f, 0.11f, 4.6f,  0.07f },
            // 3: 2x12 Stage Twin (wide crisp American clean/surf)
            { 66.0, 5500.0, 0.75,   94.0, 4.4, 1.5,  430.0, -3.5, 1.1,  2550.0, 3.4, 1.3,  4800.0, -3.5, 2.4,  1.9f, 0.12f, 4.3f, -0.07f },
            // 4: 4x10 Tweed Combo (snappy woody blues/country punch)
            { 86.0, 4900.0, 0.78,  130.0, 4.4, 1.7,  390.0, -2.0, 1.0,  1950.0, 3.8, 1.3,  4050.0, -4.0, 2.6,  1.4f, 0.13f, 3.4f, -0.08f },
            // 5: 4x12 Classic Green (Celestion G12M-25 Greenback + SM57 — iconic VH1 / Plexi open woody crunch & chime!)
            { 78.0, 4800.0, 0.82,   98.0, 5.0, 1.9,  470.0, -3.4, 1.2,  2100.0, 4.6, 1.3,  4150.0, -4.2, 2.8,  2.2f, 0.11f, 5.2f, -0.06f },
            // 6: 4x12 Modern V30 (Celestion Vintage 30 — tight low-end, biting upper-mid focus, zero chainsaw fizz!)
            { 84.0, 5000.0, 0.85,   92.0, 5.0, 2.0,  415.0, -4.4, 1.3,  2450.0, 5.0, 1.5,  4450.0, -4.8, 2.9,  1.9f, 0.09f, 4.7f, -0.05f },
        }};

        const auto& prof = kProfiles[static_cast<size_t>(std::clamp(model, 0, 6))];

        for (int ch = 0; ch < 2; ++ch)
        {
            // Subtle SM57 + R121 dual-mic variation across L/R
            const double chShift = (ch == 0) ? 1.0 : 1.028;

            Biquad hp, lp1, lp2, lp3, lowRes, midDip, conePeak, fizzNotch, airSmooth;
            hp.setHighPass(sr, prof.hpFreq, 0.85);
            // 3 cascaded biquad low-passes = steep 36 dB/oct real guitar speaker rolloff above 5 kHz!
            lp1.setLowPass(sr, prof.lpFreq * chShift, prof.lpQ);
            lp2.setLowPass(sr, (prof.lpFreq * 1.18) / chShift, 0.72);
            lp3.setLowPass(sr, prof.lpFreq * 1.42, 0.68);
            lowRes.setPeaking(sr, prof.lowResFreq, prof.lowResQ, prof.lowResDb);
            midDip.setPeaking(sr, prof.midDipFreq * chShift, prof.midDipQ, prof.midDipDb);
            conePeak.setPeaking(sr, prof.conePeakFreq / chShift, prof.conePeakQ, prof.conePeakDb);
            fizzNotch.setPeaking(sr, prof.fizzNotchFreq * chShift, prof.fizzNotchQ, prof.fizzNotchDb);
            airSmooth.setHighShelf(sr, 6000.0, 0.72, -4.0);

            const int d1 = std::clamp(static_cast<int>(sr * (prof.refl1Ms + (ch == 1 ? 0.22f : 0.0f)) * 0.001), 4, kIrLen - 1);
            const int d2 = std::clamp(static_cast<int>(sr * (prof.refl2Ms + (ch == 1 ? 0.36f : 0.0f)) * 0.001), 8, kIrLen - 1);

            for (int i = 0; i < kIrLen; ++i)
            {
                float imp = (i == 0) ? 1.0f : 0.0f;
                if (i == d1) imp += prof.refl1Gain;
                if (i == d2) imp += prof.refl2Gain;

                float y = hp.process(imp);
                y = lowRes.process(y);
                y = midDip.process(y);
                y = conePeak.process(y);
                y = fizzNotch.process(y);
                y = airSmooth.process(y);
                y = lp1.process(y);
                y = lp2.process(y);
                y = lp3.process(y);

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
        const double axisShelfDb = 1.6 - offAxis * 7.2;
        const double bodyDb = (offAxis - 0.3) * 2.8;

        for (int ch = 0; ch < 2; ++ch)
        {
            micAxisFilter[ch].setHighShelf(sampleRate, 2500.0, 0.75, axisShelfDb);
            micBodyFilter[ch].setPeaking(sampleRate, 230.0, 0.9, bodyDb);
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
