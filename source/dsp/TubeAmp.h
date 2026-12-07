#pragma once

#include "Biquad.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>

namespace openrig::dsp {

// Circuit-inspired 12AX7 triode gain stage with:
// - Smooth asymmetric vacuum-tube saturation (warm 2nd + 3rd harmonics, zero harsh piecewise kinks)
// - Dynamic grid-conduction bias shift (models coupling capacitor charging on loud transients)
// - Inter-stage coupling high-pass filter (keeps low-end tight and mud-free)
// - Miller-effect capacitance low-pass filter (tames ultrasonic fizz between cascaded stages!)
struct TriodeStage {
    Biquad couplingHp;
    Biquad millerLp;
    DcBlocker dc;
    float gridEnv = 0.0f;
    float gridAtt = 0.99f;
    float gridRel = 0.999f;

    void prepare(double osRate) noexcept
    {
        dc.prepare(osRate);
        gridAtt = static_cast<float>(std::exp(-1.0 / (osRate * 0.0025)));
        gridRel = static_cast<float>(std::exp(-1.0 / (osRate * 0.055)));
        reset();
    }

    void configure(double osRate, double hpFreq, double millerFreq) noexcept
    {
        couplingHp.setHighPass(osRate, hpFreq, 0.707);
        millerLp.setLowPass(osRate, millerFreq, 0.68);
    }

    void reset() noexcept
    {
        couplingHp.reset();
        millerLp.reset();
        dc.reset();
        gridEnv = 0.0f;
    }

    inline float process(float x, float drive, float staticBias, float gridShiftAmt, bool coldClipper = false) noexcept
    {
        float s = couplingHp.process(x) * drive;

        // Track positive grid-conduction current (dynamically shifts bias slightly negative on hard pick attacks)
        const float posPeak = std::max(0.0f, s - 0.35f);
        const float c = (posPeak > gridEnv) ? gridAtt : gridRel;
        gridEnv = c * gridEnv + (1.0f - c) * posPeak;
        const float dynBias = staticBias - gridEnv * gridShiftAmt;

        float y = 0.0f;
        if (coldClipper)
        {
            // Authentic 5150 / SLO 39k-ohm cathode-resistor cold-clipper stage:
            // Biased close to cutoff so negative excursion clips gently & early while positive swings open,
            // creating rich even-order harmonic grind and percussive pick snap without harsh fizz.
            const float v = s + dynBias;
            const float pos = std::tanh(v * 0.72f) * 1.12f;
            const float neg = (v < 0.0f) ? (std::tanh(v * 1.65f) * 0.56f) : pos;
            const float zOff = (staticBias >= 0.0f)
                ? (std::tanh(staticBias * 0.72f) * 1.12f)
                : (std::tanh(staticBias * 1.65f) * 0.56f);
            y = ((v >= 0.0f) ? pos : neg) - zOff;
        }
        else
        {
            // Smooth 12AX7 common-cathode asymmetric soft saturation (continuous C1 knee)
            const float v = s + dynBias;
            const float pos = std::tanh(v * 0.86f);
            const float neg = std::tanh(v * 1.12f) * 0.88f;
            const float zOff = (staticBias >= 0.0f)
                ? std::tanh(staticBias * 0.86f)
                : (std::tanh(staticBias * 1.12f) * 0.88f);
            y = ((v >= 0.0f) ? pos : neg) - zOff;
        }

        y = dc.process(y);
        return millerLp.process(y);
    }
};

// 13 studio-voiced clean-room guitar amplifiers running at 4x oversampling:
//  0: Blackface Clean    ('65 Deluxe-style shimmering scooped American clean/breakup)
//  1: Showstage Clean    ('64 Twin/Showman ultra-high-headroom pedal platform)
//  2: Tweed Deluxe       ('55 woody mid-forward crunch, lush tube rectifier sag)
//  3: British Chime      ('63 AC30 Class-A EL84 sparkle & chime)
//  4: Boutique ODS       ('82 Dumble-style velvety singing midrange overdrive)
//  5: Plexi Super Lead   ('68 100W EL34 classic British rock roar)
//  6: Hot-Rod 80s Lead   (modded 80s JCM800 tight crunch & singing lead)
//  7: Modern High-Gain   (90s Dual-Rectifier massive low-end & thick saturation)
//  8: Tight Metal 100    (surgical modern metal/djent precision)
//  9: Studio Console DI  (clean warm transformer console preamp)
// 10: Prophesy EL34      (rack-preamp thrash articulation -> cranked EL34 100/100)
// 11: EV-5149            (EVH 5150-style 4-stage preamp w/ 39k cold clipper + 6L6 Resonance/Presence)
// 12: Dumbbell           (Dumble Steel String Singer / ODS clean-push: ultra-fast transient response,
//                         zero-sag 100W 6L6 headroom, piano-like lows, & vocal midrange bloom)
class TubeAmp {
public:
    struct Settings {
        bool enabled = true;
        int model = 0;         // 0..12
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

        for (auto& st : stages)
            st.prepare(oversampledRate);
        dcPower.prepare(oversampledRate);

        sagAttack = static_cast<float>(std::exp(-1.0 / (oversampledRate * 0.014)));
        sagRelease = static_cast<float>(std::exp(-1.0 / (oversampledRate * 0.165)));

        updateVoicing(Settings{}, true);
        reset();
    }

    void reset()
    {
        oversampling.reset();
        inHp.reset();
        inLp.reset();
        brightFilter.reset();
        for (auto& st : stages)
            st.reset();
        bassFilter.reset();
        midFilter.reset();
        trebleFilter.reset();
        speakerResonance.reset();
        presenceFilter.reset();
        outTransformerLp.reset();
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

        updateVoicing(s, false);

        if (monoBuffer.getNumSamples() < numSamples)
            monoBuffer.setSize(1, numSamples, false, false, true);

        std::copy(samples, samples + numSamples, monoBuffer.getWritePointer(0));

        juce::dsp::AudioBlock<float> block(monoBuffer.getArrayOfWritePointers(), 1, static_cast<size_t>(numSamples));
        auto osBlock = oversampling.processSamplesUp(block);

        auto* osData = osBlock.getChannelPointer(0);
        const int osSamples = static_cast<int>(osBlock.getNumSamples());

        const float gNorm = std::clamp(s.gain, 0.0f, 10.0f) * 0.1f;
        const float mNorm = std::clamp(s.master, 0.0f, 10.0f) * 0.1f;
        // Full, responsive tube-amp gain taper: juicy saturation from 4-7, singing liquid sustain 8-10
        const float gCurve = 0.22f + 0.78f * std::pow(gNorm, 0.82f);

        // Per-amp gain staging (full harmonic gain & sustain, kept smooth by per-stage Miller LPFs + cab rolloff!)
        int numStages = 2;
        float d1 = 2.4f, d2 = 2.0f, d3 = 0.0f, d4 = 0.0f;
        float b1 = 0.08f, b2 = -0.06f, b3 = 0.07f, b4 = -0.05f;
        float gridShift = 0.16f;
        bool stage3ColdClipper = false;
        float powerDrive = 1.35f;
        float sagAmount = 0.14f;
        float outputComp = 0.88f;
        bool isDirectConsole = false;

        switch (s.model)
        {
            case 0: // Blackface Clean (sparkling clean 2-4, juicy breakup 5-8, singing blues 9-10)
                numStages = 2;
                d1 = 1.45f + gCurve * 4.4f;
                d2 = 1.25f + gCurve * 2.8f;
                b1 = 0.06f; b2 = -0.04f; gridShift = 0.11f;
                powerDrive = 1.00f + mNorm * 1.75f;
                sagAmount = 0.12f; outputComp = 0.94f;
                break;

            case 1: // Showstage Clean (high-headroom stage clean, warm push when cranked)
                numStages = 2;
                d1 = 1.15f + gCurve * 2.8f;
                d2 = 1.00f + gCurve * 1.8f;
                b1 = 0.03f; b2 = -0.02f; gridShift = 0.06f;
                powerDrive = 0.82f + mNorm * 1.35f;
                sagAmount = 0.05f; outputComp = 1.00f;
                break;

            case 2: // Tweed Deluxe (rich woody saggy 5E3 roar)
                numStages = 2;
                d1 = 2.20f + gCurve * 7.2f;
                d2 = 1.85f + gCurve * 5.0f;
                b1 = 0.14f; b2 = -0.10f; gridShift = 0.24f;
                powerDrive = 1.30f + mNorm * 2.85f;
                sagAmount = 0.28f; outputComp = 0.86f;
                break;

            case 3: // British Chime (Class-A EL84 sparkle & cranked Vox grind)
                numStages = 2;
                d1 = 1.90f + gCurve * 6.0f;
                d2 = 1.65f + gCurve * 4.2f;
                b1 = 0.10f; b2 = -0.07f; gridShift = 0.18f;
                powerDrive = 1.20f + mNorm * 2.55f;
                sagAmount = 0.18f; outputComp = 0.88f;
                break;

            case 4: // Boutique ODS (thick velvety singing Dumble-style overdrive)
                numStages = 3;
                d1 = 2.15f + gCurve * 6.8f;
                d2 = 1.75f + gCurve * 4.8f;
                d3 = 1.50f + gCurve * 3.6f;
                b1 = 0.09f; b2 = -0.07f; b3 = 0.06f; gridShift = 0.20f;
                powerDrive = 1.20f + mNorm * 2.20f;
                sagAmount = 0.15f; outputComp = 0.84f;
                break;

            case 5: // Plexi Super Lead (100W EL34 classic British rock roar & singing sustain)
                numStages = 3;
                d1 = 2.50f + gCurve * 7.8f;
                d2 = 1.95f + gCurve * 5.2f;
                d3 = 1.55f + gCurve * 3.4f;
                b1 = 0.12f; b2 = -0.09f; b3 = 0.08f; gridShift = 0.22f;
                powerDrive = 1.45f + mNorm * 2.95f;
                sagAmount = 0.19f; outputComp = 0.82f;
                break;

            case 6: // Hot-Rod 80s Lead (modded JCM800 tight crunch & searing 80s shred)
                numStages = 3;
                d1 = 3.00f + gCurve * 9.2f;
                d2 = 2.35f + gCurve * 6.4f;
                d3 = 1.90f + gCurve * 4.6f;
                b1 = 0.13f; b2 = -0.10f; b3 = 0.09f; gridShift = 0.20f;
                powerDrive = 1.40f + mNorm * 2.50f;
                sagAmount = 0.12f; outputComp = 0.80f;
                break;

            case 7: // Modern High-Gain (90s Dual-Rectifier massive saturated metal wall)
                numStages = 4;
                d1 = 3.20f + gCurve * 9.8f;
                d2 = 2.40f + gCurve * 6.4f;
                d3 = 1.95f + gCurve * 4.6f;
                d4 = 1.60f + gCurve * 3.4f;
                b1 = 0.12f; b2 = -0.10f; b3 = 0.14f; b4 = -0.08f; gridShift = 0.18f;
                powerDrive = 1.35f + mNorm * 2.25f;
                sagAmount = 0.10f; outputComp = 0.78f;
                break;

            case 8: // Tight Metal 100 (ferocious surgical modern metal / djent)
                numStages = 4;
                d1 = 3.50f + gCurve * 10.6f;
                d2 = 2.55f + gCurve * 6.8f;
                d3 = 2.05f + gCurve * 4.8f;
                d4 = 1.65f + gCurve * 3.6f;
                b1 = 0.10f; b2 = -0.09f; b3 = 0.12f; b4 = -0.07f; gridShift = 0.14f;
                powerDrive = 1.25f + mNorm * 2.00f;
                sagAmount = 0.05f; outputComp = 0.76f;
                break;

            case 9: // Studio Console DI
                isDirectConsole = true;
                d1 = 0.85f + gNorm * 2.2f;
                powerDrive = 0.85f + mNorm * 0.90f;
                outputComp = 1.00f;
                break;

            case 10: // Prophesy EL34 (razor-tight Megadeth thrash crunch -> cranked EL34 100/100)
                numStages = 4;
                d1 = 3.10f + gCurve * 9.4f;
                d2 = 2.35f + gCurve * 6.2f;
                d3 = 1.85f + gCurve * 4.4f;
                d4 = 1.50f + gCurve * 3.2f;
                b1 = 0.09f; b2 = -0.08f; b3 = 0.09f; b4 = -0.06f; gridShift = 0.13f;
                powerDrive = 1.50f + mNorm * 2.85f;
                sagAmount = 0.07f; outputComp = 0.80f;
                break;

            case 11: // EV-5149 (Explosive Variac'd Brown Sound -> full 5150 lead roar!)
                numStages = 4;
                d1 = 2.85f + gCurve * 8.6f;
                d2 = 2.25f + gCurve * 5.8f;
                d3 = 2.00f + gCurve * 4.6f; // 39k cold-clipper stage: explosive harmonic pinch & woody crunch!
                d4 = 1.60f + gCurve * 3.4f;
                b1 = 0.11f; b2 = -0.08f; b3 = -0.30f; b4 = 0.09f;
                gridShift = 0.22f;
                stage3ColdClipper = true;
                powerDrive = 1.55f + mNorm * 2.95f;
                sagAmount = 0.22f; outputComp = 0.82f;
                break;

            default: // 12: Dumbbell (Dumble SSS / ODS clean-push: ultra-fast response, near-zero sag, glassy 6L6 headroom)
                numStages = 2;
                d1 = 1.45f + gCurve * 3.9f;
                d2 = 1.30f + gCurve * 2.7f;
                b1 = 0.06f; b2 = -0.05f;
                gridShift = 0.07f; // minimal grid bias shift -> instantaneous pick-attack speed!
                powerDrive = 0.92f + mNorm * 1.45f;
                sagAmount = 0.04f; // "really fast... unwavering and they don't sag"
                outputComp = 0.96f;
                break;
        }

        const float masterMakeup = 0.28f + 0.88f * mNorm;

        for (int i = 0; i < osSamples; ++i)
        {
            float x = osData[i];
            x = inHp.process(x);
            x = inLp.process(x);
            if (s.bright)
                x = brightFilter.process(x);

            if (isDirectConsole)
            {
                x = std::tanh(x * d1 * 0.65f) / 0.65f;
                x = bassFilter.process(x);
                x = midFilter.process(x);
                x = trebleFilter.process(x);
                x = presenceFilter.process(x);
                x = std::tanh(x * powerDrive * 0.55f) / 0.55f;
                osData[i] = x * masterMakeup * outputComp;
                continue;
            }

            // Cascaded 12AX7 preamp stages with Miller LPF + natural inter-stage coupling
            x = stages[0].process(x, d1, b1, gridShift, false);
            x = stages[1].process(x * 0.84f, d2, b2, gridShift, false);
            if (numStages >= 3)
                x = stages[2].process(x * 0.80f, d3, b3, gridShift, stage3ColdClipper);
            if (numStages >= 4)
                x = stages[3].process(x * 0.82f, d4, b4, gridShift * 0.85f, false);

            // Passive-voiced Amp Tone Stack
            x = bassFilter.process(x);
            x = midFilter.process(x);
            x = trebleFilter.process(x);

            // Power amp B+ rectifier sag envelope
            const float absX = std::abs(x);
            const float c = (absX > sagEnv) ? sagAttack : sagRelease;
            sagEnv = c * sagEnv + (1.0f - c) * absX;
            const float sagMod = 1.0f / (1.0f + sagEnv * sagAmount * 1.9f);

            // Push-pull power tube stage (smooth warm odd-harmonic compression)
            const float pIn = x * powerDrive * sagMod;
            x = std::tanh(pIn * 0.88f) * 0.86f + 0.14f * (pIn / (1.0f + std::abs(pIn)));
            x = dcPower.process(x);

            // Power-amp negative feedback: Speaker Cabinet Resonance thump + Presence + Output Transformer rolloff
            x = speakerResonance.process(x);
            x = presenceFilter.process(x);
            x = outTransformerLp.process(x);

            osData[i] = x * masterMakeup * outputComp;
        }

        oversampling.processSamplesDown(block);
        std::copy(monoBuffer.getReadPointer(0), monoBuffer.getReadPointer(0) + numSamples, samples);
    }

private:
    void updateVoicing(const Settings& s, bool force) noexcept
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

        const double bassDb = (s.bass - 5.0) * 2.0;
        const double midDb  = (s.mid - 5.0) * 2.2;
        const double trebDb = (s.treble - 5.0) * 2.0;
        const double presDb = (s.presence - 5.0) * 1.8;

        // Per-amp circuit-accurate coupling HPFs, Miller capacitance LPFs, tone stack, and speaker impedance thump
        double inHpF = 70.0, inLpF = 8500.0;
        double s1Hp = 65.0,  s1Lp = 6800.0;
        double s2Hp = 110.0, s2Lp = 6200.0;
        double s3Hp = 160.0, s3Lp = 5600.0;
        double s4Hp = 140.0, s4Lp = 5400.0;

        double bassF = 110.0, midF = 650.0, midBase = 0.0, trebF = 2500.0, presF = 3800.0;
        double resF = 95.0, resDb = 2.0, outLpF = 7200.0;

        switch (s.model)
        {
            case 0: // Blackface Clean
                inHpF = 60.0; inLpF = 10500.0;
                s1Hp = 55.0; s1Lp = 9500.0; s2Hp = 85.0; s2Lp = 8200.0;
                bassF = 105.0; midF = 500.0; midBase = -3.2; trebF = 2700.0; presF = 4200.0;
                resF = 98.0; resDb = 1.8; outLpF = 8800.0;
                break;

            case 1: // Showstage Clean
                inHpF = 48.0; inLpF = 12000.0;
                s1Hp = 45.0; s1Lp = 11500.0; s2Hp = 65.0; s2Lp = 10500.0;
                bassF = 95.0; midF = 460.0; midBase = -2.0; trebF = 2900.0; presF = 4600.0;
                resF = 90.0; resDb = 2.0; outLpF = 10500.0;
                break;

            case 2: // Tweed Deluxe
                inHpF = 72.0; inLpF = 7800.0;
                s1Hp = 70.0; s1Lp = 6200.0; s2Hp = 115.0; s2Lp = 5200.0;
                bassF = 120.0; midF = 700.0; midBase = 2.6; trebF = 2200.0; presF = 3300.0;
                resF = 108.0; resDb = 2.4; outLpF = 6500.0;
                break;

            case 3: // British Chime
                inHpF = 80.0; inLpF = 9800.0;
                s1Hp = 75.0; s1Lp = 8200.0; s2Hp = 130.0; s2Lp = 7200.0;
                bassF = 115.0; midF = 860.0; midBase = 1.2; trebF = 3000.0; presF = 4500.0;
                resF = 110.0; resDb = 1.6; outLpF = 8000.0;
                break;

            case 4: // Boutique ODS (velvety smooth vocal midrange)
                inHpF = 78.0; inLpF = 7600.0;
                s1Hp = 75.0; s1Lp = 6000.0; s2Hp = 125.0; s2Lp = 5200.0; s3Hp = 145.0; s3Lp = 4800.0;
                bassF = 112.0; midF = 740.0; midBase = 3.0; trebF = 2350.0; presF = 3600.0;
                resF = 96.0; resDb = 2.2; outLpF = 6800.0;
                break;

            case 5: // Plexi Super Lead
                inHpF = 90.0; inLpF = 8200.0;
                s1Hp = 95.0; s1Lp = 6600.0; s2Hp = 160.0; s2Lp = 5600.0; s3Hp = 150.0; s3Lp = 5200.0;
                bassF = 122.0; midF = 800.0; midBase = 2.2; trebF = 2450.0; presF = 3900.0;
                resF = 98.0; resDb = 2.5; outLpF = 7000.0;
                break;

            case 6: // Hot-Rod 80s Lead
                inHpF = 110.0; inLpF = 7800.0;
                s1Hp = 115.0; s1Lp = 6000.0; s2Hp = 195.0; s2Lp = 5100.0; s3Hp = 175.0; s3Lp = 4800.0;
                bassF = 112.0; midF = 920.0; midBase = 2.4; trebF = 2750.0; presF = 4200.0;
                resF = 92.0; resDb = 2.4; outLpF = 6600.0;
                break;

            case 7: // Modern High-Gain (Dual-Recto thickness without fizz)
                inHpF = 115.0; inLpF = 7200.0;
                s1Hp = 115.0; s1Lp = 5800.0; s2Hp = 210.0; s2Lp = 5000.0;
                s3Hp = 185.0; s3Lp = 4600.0; s4Hp = 130.0; s4Lp = 4800.0;
                bassF = 102.0; midF = 680.0; midBase = -1.6; trebF = 2600.0; presF = 4100.0;
                resF = 85.0; resDb = 3.0; outLpF = 6400.0;
                break;

            case 8: // Tight Metal 100
                inHpF = 150.0; inLpF = 7000.0;
                s1Hp = 155.0; s1Lp = 5600.0; s2Hp = 270.0; s2Lp = 4900.0;
                s3Hp = 220.0; s3Lp = 4500.0; s4Hp = 150.0; s4Lp = 4700.0;
                bassF = 98.0; midF = 880.0; midBase = 1.4; trebF = 2750.0; presF = 4300.0;
                resF = 88.0; resDb = 2.6; outLpF = 6400.0;
                break;

            case 9: // Studio Console DI
                inHpF = 35.0; inLpF = 17500.0;
                bassF = 100.0; midF = 900.0; midBase = 0.0; trebF = 3500.0; presF = 7500.0;
                resF = 80.0; resDb = 0.0; outLpF = 17500.0;
                break;

            case 10: // Prophesy EL34
                inHpF = 135.0; inLpF = 7600.0;
                s1Hp = 140.0; s1Lp = 6000.0; s2Hp = 245.0; s2Lp = 5200.0;
                s3Hp = 195.0; s3Lp = 4900.0; s4Hp = 140.0; s4Lp = 5100.0;
                bassF = 112.0; midF = 1280.0; midBase = 3.0; trebF = 2850.0; presF = 4400.0;
                resF = 92.0; resDb = 2.4; outLpF = 6800.0;
                break;

            case 11: // EV-5149 (open Brown Sound upper-mid chime, 920 Hz woody bark, 92 Hz cab thump, smooth 7.2 kHz transformer)
                inHpF = 115.0; inLpF = 8200.0;
                s1Hp = 110.0; s1Lp = 6600.0; s2Hp = 185.0; s2Lp = 5800.0;
                s3Hp = 165.0; s3Lp = 5400.0; s4Hp = 125.0; s4Lp = 5600.0;
                bassF = 102.0; midF = 920.0; midBase = 2.8; trebF = 2500.0; presF = 3850.0;
                resF = 92.0; resDb = 2.6; outLpF = 7200.0;
                break;

            default: // 12: Dumbbell (Dumble Steel String Singer / ODS: deep piano lows, 790 Hz vocal mid bloom, silky 9.2 kHz top)
                inHpF = 48.0; inLpF = 11500.0;
                s1Hp = 45.0; s1Lp = 9200.0; s2Hp = 75.0; s2Lp = 8400.0;
                bassF = 92.0; midF = 790.0; midBase = 2.4; trebF = 2750.0; presF = 4300.0;
                resF = 88.0; resDb = 2.8; outLpF = 9400.0;
                break;
        }

        inHp.setHighPass(oversampledRate, inHpF, 0.707);
        inLp.setLowPass(oversampledRate, inLpF, 0.707);
        brightFilter.setHighShelf(oversampledRate, 2300.0, 0.75, 3.8);

        stages[0].configure(oversampledRate, s1Hp, s1Lp);
        stages[1].configure(oversampledRate, s2Hp, s2Lp);
        stages[2].configure(oversampledRate, s3Hp, s3Lp);
        stages[3].configure(oversampledRate, s4Hp, s4Lp);

        bassFilter.setLowShelf(oversampledRate, bassF, 0.85, bassDb);
        midFilter.setPeaking(oversampledRate, midF, 0.85, midDb + midBase);
        trebleFilter.setHighShelf(oversampledRate, trebF, 0.80, trebDb);
        speakerResonance.setPeaking(oversampledRate, resF, 1.55, resDb);
        presenceFilter.setHighShelf(oversampledRate, presF, 0.75, presDb);
        outTransformerLp.setLowPass(oversampledRate, outLpF, 0.707);
    }

    double baseSampleRate = 48000.0;
    double oversampledRate = 192000.0;
    juce::dsp::Oversampling<float> oversampling;
    juce::AudioBuffer<float> monoBuffer;

    Settings last{};
    Biquad inHp, inLp, brightFilter;
    TriodeStage stages[4];
    Biquad bassFilter, midFilter, trebleFilter;
    Biquad speakerResonance, presenceFilter, outTransformerLp;
    DcBlocker dcPower;

    float sagEnv = 0.0f;
    float sagAttack = 0.99f;
    float sagRelease = 0.999f;
};

} // namespace openrig::dsp
