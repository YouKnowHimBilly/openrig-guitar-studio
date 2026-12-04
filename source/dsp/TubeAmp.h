#pragma once

#include "Biquad.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>

namespace openrig::dsp {

// 11 distinct clean-room guitar amp voicings running at 4x oversampling:
// 0: Blackface Clean    (scooped mid, shimmering American clean/breakup)
// 1: Showstage Clean    (massive ultra-clean pedal-platform headroom)
// 2: Tweed Deluxe       (raw mid-forward woody crunch, lush rectifier sag)
// 3: British Chime      (EL84 Class-A sparkle and chime)
// 4: Boutique ODS       (smooth singing mid-rich fusion/blues overdrive)
// 5: Plexi Super Lead   (classic British 100W rock crunch & lead)
// 6: Hot-Rod 80s Lead   (modded 80s British high-mid crunch & liquid lead)
// 7: Modern High-Gain   (cascaded 4-stage aggressive rock/metal roar)
// 8: Tight Metal 100    (razor-tight sub-bass, surgical high-gain bite)
// 9: Studio Console DI  (clean warm transformer preamp with console EQ)
// 10: Prophesy EL34     (rack-preamp thrash clarity into cranked EL34 100/100 power amp)
class TubeAmp {
public:
    struct Settings {
        bool enabled = true;
        int model = 0;         // 0..10
        float gain = 4.2f;     // 0..10
        float bass = 5.0f;     // 0..10
        float mid = 5.0f;      // 0..10
        float treble = 5.5f;   // 0..10
        float presence = 5.0f; // 0..10
        float master = 6.0f;   // 0..10
        bool bright = false;
    };

    TubeAmp()
        : oversampling(1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true)
    {}

    void prepare(double sr, int maxBlockSize)
    {
        baseSampleRate = std::max(1000.0, sr);
        oversampling.initProcessing(static_cast<size_t>(std::max(1, maxBlockSize)));
        oversampledRate = baseSampleRate * static_cast<double>(oversampling.getOversamplingFactor());

        monoBuffer.setSize(1, std::max(1, maxBlockSize));

        dcStage1.prepare(oversampledRate);
        dcStage2.prepare(oversampledRate);
        dcPower.prepare(oversampledRate);

        sagAttack = static_cast<float>(std::exp(-1.0 / (oversampledRate * 0.012)));
        sagRelease = static_cast<float>(std::exp(-1.0 / (oversampledRate * 0.140)));

        updateToneStack(Settings{}, true);
        reset();
    }

    void reset()
    {
        oversampling.reset();
        inHp.reset();
        brightFilter.reset();
        interStageHp.reset();
        interStageLp.reset();
        bassFilter.reset();
        midFilter.reset();
        trebleFilter.reset();
        presenceFilter.reset();
        outTransformerLp.reset();
        dcStage1.reset();
        dcStage2.reset();
        dcPower.reset();
        sagEnv = 0.0f;
    }

    float getLatencyInSamples() const noexcept
    {
        return oversampling.getLatencyInSamples();
    }

    void processMono(float* samples, int numSamples, const Settings& s)
    {
        if (!s.enabled || numSamples <= 0)
            return;

        updateToneStack(s, false);

        if (monoBuffer.getNumSamples() < numSamples)
            monoBuffer.setSize(1, numSamples, false, false, true);

        std::copy(samples, samples + numSamples, monoBuffer.getWritePointer(0));

        juce::dsp::AudioBlock<float> block(monoBuffer.getArrayOfWritePointers(), 1, static_cast<size_t>(numSamples));
        auto osBlock = oversampling.processSamplesUp(block);

        auto* osData = osBlock.getChannelPointer(0);
        const int osSamples = static_cast<int>(osBlock.getNumSamples());

        const float gNorm = std::clamp(s.gain, 0.0f, 10.0f) * 0.1f;
        const float mNorm = std::clamp(s.master, 0.0f, 10.0f) * 0.1f;

        float stage1Drive = 1.4f;
        float stage2Drive = 1.2f;
        float stage3Drive = 0.0f;
        float bias1 = 0.08f;
        float bias2 = -0.06f;
        float powerDrive = 1.2f;
        float sagAmount = 0.12f;
        float outputComp = 0.9f;
        bool isDirectConsole = false;

        switch (s.model)
        {
            case 0: // Blackface Clean
                stage1Drive = 1.1f + gNorm * 3.8f;
                stage2Drive = 1.0f + gNorm * 2.2f;
                bias1 = 0.06f; bias2 = -0.04f;
                powerDrive = 0.9f + mNorm * 1.8f;
                sagAmount = 0.10f; outputComp = 0.95f;
                break;
            case 1: // Showstage Clean (ultra high headroom Twin/Showman)
                stage1Drive = 0.85f + gNorm * 2.2f;
                stage2Drive = 0.85f + gNorm * 1.4f;
                bias1 = 0.03f; bias2 = -0.02f;
                powerDrive = 0.75f + mNorm * 1.2f;
                sagAmount = 0.04f; outputComp = 1.02f;
                break;
            case 2: // Tweed Deluxe
                stage1Drive = 1.5f + gNorm * 6.8f;
                stage2Drive = 1.3f + gNorm * 4.2f;
                bias1 = 0.15f; bias2 = -0.11f;
                powerDrive = 1.1f + mNorm * 3.0f;
                sagAmount = 0.28f; outputComp = 0.88f;
                break;
            case 3: // British Chime
                stage1Drive = 1.3f + gNorm * 5.2f;
                stage2Drive = 1.2f + gNorm * 3.4f;
                bias1 = 0.10f; bias2 = -0.08f;
                powerDrive = 1.0f + mNorm * 2.5f;
                sagAmount = 0.16f; outputComp = 0.90f;
                break;
            case 4: // Boutique ODS (smooth singing midrange overdrive)
                stage1Drive = 1.6f + gNorm * 8.0f;
                stage2Drive = 1.5f + gNorm * 6.4f;
                stage3Drive = 0.6f + gNorm * 2.8f;
                bias1 = 0.09f; bias2 = -0.07f;
                powerDrive = 1.05f + mNorm * 2.1f;
                sagAmount = 0.14f; outputComp = 0.86f;
                break;
            case 5: // Plexi Super Lead
                stage1Drive = 2.0f + gNorm * 9.5f;
                stage2Drive = 1.6f + gNorm * 6.8f;
                stage3Drive = 0.8f + gNorm * 2.2f;
                bias1 = 0.15f; bias2 = -0.12f;
                powerDrive = 1.3f + mNorm * 3.2f;
                sagAmount = 0.18f; outputComp = 0.82f;
                break;
            case 6: // Hot-Rod 80s Lead (modded JCM800 / searing upper-mid crunch)
                stage1Drive = 2.3f + gNorm * 11.4f;
                stage2Drive = 2.0f + gNorm * 8.8f;
                stage3Drive = 1.1f + gNorm * 4.4f;
                bias1 = 0.14f; bias2 = -0.12f;
                powerDrive = 1.25f + mNorm * 2.6f;
                sagAmount = 0.12f; outputComp = 0.80f;
                break;
            case 7: // Modern High-Gain (massive 90s dual-recto roar)
                stage1Drive = 2.6f + gNorm * 13.5f;
                stage2Drive = 2.2f + gNorm * 10.5f;
                stage3Drive = 1.4f + gNorm * 6.2f;
                bias1 = 0.18f; bias2 = -0.16f;
                powerDrive = 1.2f + mNorm * 2.4f;
                sagAmount = 0.09f; outputComp = 0.78f;
                break;
            case 8: // Tight Metal 100 (razor-tight modern metal/djent)
                stage1Drive = 3.0f + gNorm * 15.5f;
                stage2Drive = 2.5f + gNorm * 12.0f;
                stage3Drive = 1.8f + gNorm * 7.8f;
                bias1 = 0.16f; bias2 = -0.14f;
                powerDrive = 1.15f + mNorm * 2.0f;
                sagAmount = 0.04f; outputComp = 0.76f;
                break;
            case 9: // Studio Console DI (clean transformer preamp)
                isDirectConsole = true;
                stage1Drive = 0.75f + gNorm * 2.4f;
                powerDrive = 0.8f + mNorm * 0.9f;
                outputComp = 1.0f;
                break;
            default: // 10: Prophesy EL34 (razor-articulate rack preamp -> cranked EL34 100/100 power amp)
                stage1Drive = 2.5f + gNorm * 11.8f;
                stage2Drive = 2.1f + gNorm * 9.2f;
                stage3Drive = 1.2f + gNorm * 4.8f;
                bias1 = 0.11f; bias2 = -0.09f;
                powerDrive = 1.38f + mNorm * 3.1f; // assertive EL34 push-pull harmonic bark
                sagAmount = 0.06f; outputComp = 0.79f;
                break;
        }

        const float masterMakeup = 0.25f + 0.95f * mNorm;

        for (int i = 0; i < osSamples; ++i)
        {
            float x = osData[i];
            x = inHp.process(x);
            if (s.bright)
                x = brightFilter.process(x);

            if (isDirectConsole)
            {
                x = std::tanh(x * stage1Drive * 0.65f) / 0.65f;
                x = bassFilter.process(x);
                x = midFilter.process(x);
                x = trebleFilter.process(x);
                x = presenceFilter.process(x);
                x = std::tanh(x * powerDrive * 0.55f) / 0.55f;
                osData[i] = x * masterMakeup * outputComp;
                continue;
            }

            // Triode Stage 1
            x = triodeShape(x * stage1Drive, bias1);
            x = dcStage1.process(x);
            x = interStageHp.process(x);
            x = interStageLp.process(x);

            // Triode Stage 2
            x = triodeShape(x * stage2Drive, bias2);
            x = dcStage2.process(x);

            // Cascaded Stage 3 (ODS, Plexi, Hot-Rod 80s, Modern High-Gain, Tight Metal)
            if (stage3Drive > 0.01f)
                x = triodeShape(x * stage3Drive, (s.model == 4) ? 0.06f : 0.11f);

            // Tone stack
            x = bassFilter.process(x);
            x = midFilter.process(x);
            x = trebleFilter.process(x);

            // Power amp sag envelope
            const float absX = std::abs(x);
            const float c = (absX > sagEnv) ? sagAttack : sagRelease;
            sagEnv = c * sagEnv + (1.0f - c) * absX;
            const float sagMod = 1.0f / (1.0f + sagEnv * sagAmount * 2.2f);

            // Push-pull power stage
            const float pIn = x * powerDrive * sagMod;
            x = std::tanh(pIn) * 0.85f + 0.15f * std::atan(pIn * 1.4f) * (2.0f / 3.14159265f);
            x = dcPower.process(x);

            // Negative-feedback Presence + Output transformer rolloff
            x = presenceFilter.process(x);
            x = outTransformerLp.process(x);

            osData[i] = x * masterMakeup * outputComp;
        }

        oversampling.processSamplesDown(block);
        std::copy(monoBuffer.getReadPointer(0), monoBuffer.getReadPointer(0) + numSamples, samples);
    }

private:
    static inline float triodeShape(float x, float bias) noexcept
    {
        const float shifted = x + bias;
        const float pos = std::tanh(shifted * 0.92f);
        const float neg = std::tanh(shifted * 1.18f) * 0.88f;
        const float zeroOffset = std::tanh(bias * 0.92f);
        return ((shifted >= 0.0f) ? pos : neg) - zeroOffset;
    }

    void updateToneStack(const Settings& s, bool force) noexcept
    {
        const bool changed = force
            || s.model != last.model
            || std::abs(s.bass - last.bass) > 0.02f
            || std::abs(s.mid - last.mid) > 0.02f
            || std::abs(s.treble - last.treble) > 0.02f
            || std::abs(s.presence - last.presence) > 0.02f
            || s.bright != last.bright;

        if (!changed)
            return;

        last = s;

        const double bassDb = (s.bass - 5.0) * 2.2;
        const double midDb  = (s.mid - 5.0) * 2.4;
        const double trebDb = (s.treble - 5.0) * 2.2;
        const double presDb = (s.presence - 5.0) * 1.9;

        double inHpFreq = 70.0;
        double interHpFreq = 110.0;
        double interLpFreq = 6800.0;
        double bassFreq = 115.0;
        double midFreq = 650.0;
        double midBaseDb = 0.0;
        double trebFreq = 2600.0;
        double presFreq = 3800.0;
        double outLpFreq = 9200.0;

        switch (s.model)
        {
            case 0: // Blackface Clean
                inHpFreq = 65.0; interHpFreq = 95.0; interLpFreq = 7600.0;
                bassFreq = 110.0; midFreq = 520.0; midBaseDb = -3.0; trebFreq = 2800.0; presFreq = 4200.0;
                break;
            case 1: // Showstage Clean
                inHpFreq = 52.0; interHpFreq = 75.0; interLpFreq = 8600.0;
                bassFreq = 98.0; midFreq = 480.0; midBaseDb = -2.2; trebFreq = 3000.0; presFreq = 4800.0;
                outLpFreq = 11000.0;
                break;
            case 2: // Tweed Deluxe
                inHpFreq = 75.0; interHpFreq = 125.0; interLpFreq = 5600.0;
                bassFreq = 125.0; midFreq = 720.0; midBaseDb = 2.8; trebFreq = 2250.0; presFreq = 3300.0;
                outLpFreq = 7800.0;
                break;
            case 3: // British Chime
                inHpFreq = 85.0; interHpFreq = 140.0; interLpFreq = 7400.0;
                bassFreq = 120.0; midFreq = 880.0; midBaseDb = 1.0; trebFreq = 3100.0; presFreq = 4600.0;
                break;
            case 4: // Boutique ODS
                inHpFreq = 80.0; interHpFreq = 145.0; interLpFreq = 5800.0;
                bassFreq = 115.0; midFreq = 760.0; midBaseDb = 3.2; trebFreq = 2400.0; presFreq = 3600.0;
                outLpFreq = 8200.0;
                break;
            case 5: // Plexi Super Lead
                inHpFreq = 95.0; interHpFreq = 175.0; interLpFreq = 6400.0;
                bassFreq = 130.0; midFreq = 820.0; midBaseDb = 2.2; trebFreq = 2500.0; presFreq = 3900.0;
                break;
            case 6: // Hot-Rod 80s Lead (tight upper-mid bite, vocal harmonic sustain)
                inHpFreq = 115.0; interHpFreq = 215.0; interLpFreq = 6300.0;
                bassFreq = 115.0; midFreq = 960.0; midBaseDb = 2.6; trebFreq = 2850.0; presFreq = 4400.0;
                break;
            case 7: // Modern High-Gain
                inHpFreq = 120.0; interHpFreq = 230.0; interLpFreq = 6000.0;
                bassFreq = 105.0; midFreq = 700.0; midBaseDb = -1.8; trebFreq = 2700.0; presFreq = 4300.0;
                break;
            case 8: // Tight Metal 100
                inHpFreq = 165.0; interHpFreq = 310.0; interLpFreq = 5700.0;
                bassFreq = 100.0; midFreq = 920.0; midBaseDb = 1.4; trebFreq = 2900.0; presFreq = 4500.0;
                break;
            case 9: // Studio Console DI
                inHpFreq = 35.0; interHpFreq = 40.0; interLpFreq = 16000.0;
                bassFreq = 100.0; midFreq = 900.0; midBaseDb = 0.0; trebFreq = 3500.0; presFreq = 7500.0;
                outLpFreq = 17500.0;
                break;
            default: // 10: Prophesy EL34 (tight 145 Hz rack cut, aggressive 1.9 kHz thrash snarl, crisp EL34 presence)
                inHpFreq = 145.0; interHpFreq = 275.0; interLpFreq = 6600.0;
                bassFreq = 115.0; midFreq = 1350.0; midBaseDb = 3.4; trebFreq = 2950.0; presFreq = 4700.0;
                outLpFreq = 9600.0;
                break;
        }

        inHp.setHighPass(oversampledRate, inHpFreq, 0.707);
        brightFilter.setHighShelf(oversampledRate, 2400.0, 0.75, 4.5);
        interStageHp.setHighPass(oversampledRate, interHpFreq, 0.707);
        interStageLp.setLowPass(oversampledRate, interLpFreq, 0.707);

        bassFilter.setLowShelf(oversampledRate, bassFreq, 0.85, bassDb);
        midFilter.setPeaking(oversampledRate, midFreq, 0.85, midDb + midBaseDb);
        trebleFilter.setHighShelf(oversampledRate, trebFreq, 0.80, trebDb);
        presenceFilter.setHighShelf(oversampledRate, presFreq, 0.75, presDb);
        outTransformerLp.setLowPass(oversampledRate, outLpFreq, 0.707);
    }

    double baseSampleRate = 48000.0;
    double oversampledRate = 192000.0;
    juce::dsp::Oversampling<float> oversampling;
    juce::AudioBuffer<float> monoBuffer;

    Settings last{};
    Biquad inHp, brightFilter, interStageHp, interStageLp;
    Biquad bassFilter, midFilter, trebleFilter, presenceFilter, outTransformerLp;
    DcBlocker dcStage1, dcStage2, dcPower;

    float sagEnv = 0.0f;
    float sagAttack = 0.99f;
    float sagRelease = 0.999f;
};

} // namespace openrig::dsp
