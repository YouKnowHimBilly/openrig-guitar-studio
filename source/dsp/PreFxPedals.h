#pragma once

#include "Biquad.h"
#include <algorithm>
#include <cmath>

namespace openrig::dsp {

// Slot 1:
// 0: Optical Comp
// 1: Studio FET
// 2: Clean Boost
// 3: Auto-Wah Filter
// 4: 1776 (1176-style ultra-fast FET limiting amp with program-dependent release & transformer vibe)
class CompressorPedal {
public:
    void prepare(double sr) noexcept
    {
        sampleRate = std::max(1000.0, sr);
        boostShelf.reset();
        boostShelf.setHighShelf(sampleRate, 2400.0, 0.7, 2.0);
        fetPresence.reset();
        fetPresence.setPeaking(sampleRate, 3200.0, 0.85, 1.8);
        fetDc.prepare(sampleRate);
        wahAtt = static_cast<float>(std::exp(-1.0 / (sampleRate * 0.008)));
        wahRel = static_cast<float>(std::exp(-1.0 / (sampleRate * 0.110)));
        fetFastAtt = static_cast<float>(std::exp(-1.0 / (sampleRate * 0.00025))); // 250 us FET attack
        fetFastRel = static_cast<float>(std::exp(-1.0 / (sampleRate * 0.050)));   // 50 ms snappy release
        fetSlowRel = static_cast<float>(std::exp(-1.0 / (sampleRate * 0.240)));   // 240 ms program-dependent tail
        reset();
    }

    void reset() noexcept
    {
        env = 0.0f;
        fetPeakEnv = 0.0f;
        fetSlowEnv = 0.0f;
        fetFeedback = 0.0f;
        wahEnv = 0.0f;
        wahIc1 = 0.0f;
        wahIc2 = 0.0f;
        gainReductionDb = 0.0f;
        boostShelf.reset();
        fetPresence.reset();
        fetDc.reset();
    }

    inline float processSample(float x, bool enabled, int mode, float sustainPct, float levelDb) noexcept
    {
        if (!enabled)
        {
            gainReductionDb = 0.0f;
            return x;
        }

        const float sustain = std::clamp(sustainPct, 0.0f, 100.0f) * 0.01f;
        const float outGain = std::pow(10.0f, levelDb / 20.0f);

        if (mode == 2) // Clean Boost with subtle JFET harmonic warmth
        {
            gainReductionDb = 0.0f;
            const float boostGain = std::pow(10.0f, (sustain * 12.0f) / 20.0f);
            float y = x * boostGain;
            y = boostShelf.process(y);
            y = std::tanh(y * 0.55f) / 0.55f;
            return y * outGain;
        }

        if (mode == 3) // Funky Auto-Wah Envelope Filter (Zero-delay TPT SVF bandpass + dry blend)
        {
            gainReductionDb = 0.0f;
            const float absX = std::abs(x);
            const float c = (absX > wahEnv) ? wahAtt : wahRel;
            wahEnv = c * wahEnv + (1.0f - c) * absX;

            const float drive = std::clamp(wahEnv * (2.5f + sustain * 14.0f), 0.0f, 1.0f);
            const float fc = std::clamp(280.0f + drive * 2500.0f, 180.0f, static_cast<float>(sampleRate * 0.40));
            const float g = std::tan(static_cast<float>(kPi) * fc / static_cast<float>(sampleRate));
            const float k = 1.0f / (2.6f + sustain * 3.4f);
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;

            const float v3 = x - wahIc2;
            const float v1 = a1 * wahIc1 + a2 * v3;
            const float v2 = wahIc2 + a2 * wahIc1 + a3 * v3;
            wahIc1 = 2.0f * v1 - wahIc1;
            wahIc2 = 2.0f * v2 - wahIc2;

            const float bp = v1;
            const float lp = v2;
            const float wet = 0.72f * bp * (1.8f + sustain * 1.4f) + 0.28f * lp;
            return (0.25f * x + 0.75f * wet) * outGain;
        }

        if (mode == 4) // 1776: Classic 1176-style FET Limiting Amplifier
        {
            const float inputDrive = std::pow(10.0f, (sustain * 18.0f) / 20.0f);
            const float driven = x * inputDrive;

            const float detIn = std::max(std::abs(driven), std::abs(fetFeedback) * 0.65f) + 1e-9f;
            const float cFast = (detIn > fetPeakEnv) ? fetFastAtt : fetFastRel;
            fetPeakEnv = cFast * fetPeakEnv + (1.0f - cFast) * detIn;

            const float cSlow = (detIn > fetSlowEnv) ? fetFastAtt : fetSlowRel;
            fetSlowEnv = cSlow * fetSlowEnv + (1.0f - cSlow) * detIn;

            const float envComb = 0.72f * fetPeakEnv + 0.28f * fetSlowEnv;
            const float envDb = 20.0f * std::log10(envComb);

            constexpr float threshDb = -16.0f;
            constexpr float kneeDb = 6.0f;
            const float ratio = 4.0f + sustain * sustain * 16.0f;
            const float overDb = envDb - threshDb;

            float grDb = 0.0f;
            if (overDb > -kneeDb * 0.5f)
            {
                if (overDb < kneeDb * 0.5f)
                {
                    const float t = overDb + kneeDb * 0.5f;
                    grDb = (1.0f - 1.0f / ratio) * (t * t) / (2.0f * kneeDb);
                }
                else
                {
                    grDb = overDb * (1.0f - 1.0f / ratio);
                }
            }

            gainReductionDb = grDb;
            const float grLin = std::pow(10.0f, -grDb / 20.0f);
            float y = driven * grLin;
            fetFeedback = y;

            const float xfmrDrive = 0.35f + sustain * 0.90f;
            y = (std::tanh((y * xfmrDrive) + 0.04f * sustain) - std::tanh(0.04f * sustain)) / xfmrDrive;
            y = fetDc.process(y);
            y = fetPresence.process(y);

            const float autoMakeup = std::pow(10.0f, (-sustain * 4.5f + 2.0f) / 20.0f);
            return y * autoMakeup * outGain;
        }

        // Optical (mode 0) vs Studio FET (mode 1)
        const double attackSec  = (mode == 0) ? 0.014 : 0.0025;
        const double releaseSec = (mode == 0) ? 0.160 : 0.065;
        const float ratio       = (mode == 0) ? (2.5f + sustain * 3.5f) : (4.0f + sustain * 6.0f);
        const float threshDb    = -12.0f - sustain * 28.0f;

        const float attCoeff = static_cast<float>(std::exp(-1.0 / (sampleRate * attackSec)));
        const float relCoeff = static_cast<float>(std::exp(-1.0 / (sampleRate * releaseSec)));

        const float absX = std::abs(x) + 1e-9f;
        const float c = (absX > env) ? attCoeff : relCoeff;
        env = c * env + (1.0f - c) * absX;

        const float envDb = 20.0f * std::log10(env);
        float grDb = 0.0f;
        if (envDb > threshDb)
            grDb = (envDb - threshDb) * (1.0f - 1.0f / ratio);

        gainReductionDb = grDb;
        const float makeupDb = sustain * ((mode == 0) ? 8.0f : 10.0f);
        const float totalGain = std::pow(10.0f, (-grDb + makeupDb) / 20.0f) * outGain;
        return x * totalGain;
    }

    float getGainReductionDb() const noexcept { return gainReductionDb; }

private:
    double sampleRate = 48000.0;
    float env = 0.0f;
    float fetPeakEnv = 0.0f;
    float fetSlowEnv = 0.0f;
    float fetFeedback = 0.0f;
    float fetFastAtt = 0.9f;
    float fetFastRel = 0.999f;
    float fetSlowRel = 0.9998f;
    float wahEnv = 0.0f;
    float wahAtt = 0.99f;
    float wahRel = 0.999f;
    float wahIc1 = 0.0f;
    float wahIc2 = 0.0f;
    float gainReductionDb = 0.0f;
    Biquad boostShelf;
    Biquad fetPresence;
    DcBlocker fetDc;
};

// Slot 2: 2x Oversampled Anti-Aliased Overdrive / Distortion / Fuzz Pedal
// 0: Green OD
// 1: Blues Drive
// 2: Rodent Dist
// 3: Vintage Fuzz
// 4: Unicorn (Klon Centaur-style dual-path clean/germanium-clipped transparent overdrive)
// 5: Octave Fuzz (Roger Mayer Octavia full-wave octave-up doubler + touch-sensitive Fuzz Face)
class DrivePedal {
public:
    void prepare(double sr) noexcept
    {
        sampleRate = std::max(1000.0, sr);
        const double osRate = sampleRate * 2.0;
        dcBlocker.prepare(osRate);
        octDcBlocker.prepare(osRate);
        cleanWarmth.reset();
        cleanWarmth.setPeaking(sampleRate, 420.0, 0.75, 1.8);
        octPreBand.reset();
        octPreBand.setLowPass(osRate, 1650.0, 0.707);
        aaDownLp.setLowPass(osRate, std::min(sampleRate * 0.42, 16500.0), 0.707);
        updateFilters(0, 55.0f, true);
        reset();
    }

    void reset() noexcept
    {
        preHp.reset();
        preMid.reset();
        postTone.reset();
        cleanWarmth.reset();
        octPreBand.reset();
        aaDownLp.reset();
        dcBlocker.reset();
        octDcBlocker.reset();
        prevIn = 0.0f;
    }

    void updateParameters(int type, float tonePct) noexcept
    {
        updateFilters(type, tonePct, false);
    }

    inline float processSample(float x, bool enabled, int type, float gainPct, float levelDb) noexcept
    {
        if (!enabled)
        {
            prevIn = x;
            return x;
        }

        const float g = std::clamp(gainPct, 0.0f, 100.0f) * 0.01f;
        const float outGain = std::pow(10.0f, levelDb / 20.0f);

        // 2x oversampled clipping core (prevents aliased fuzz/distortion hash before the amp!)
        const float s0 = 0.5f * (prevIn + x);
        const float s1 = x;
        prevIn = x;

        float y0 = 0.0f;
        float y1 = 0.0f;
        if (type == 4) // Unicorn: Centaur dual-path clean + germanium clip
        {
            const float cleanPath = cleanWarmth.process(x) * ((1.0f - 0.65f * g) * (1.12f + 0.48f * (1.0f - g)));
            const float d0 = processCore(s0, type, g);
            const float d1 = processCore(s1, type, g);
            const float dirty = (aaDownLp.process(d0), aaDownLp.process(d1));
            const float dirtyMix = 0.20f + 0.88f * g;
            float summed = postTone.process(cleanPath + dirty * dirtyMix * 0.70f);
            summed = std::tanh(summed * 0.62f) / 0.62f;
            return summed * outGain;
        }

        y0 = aaDownLp.process(processCore(s0, type, g));
        y1 = aaDownLp.process(processCore(s1, type, g));
        const float toned = postTone.process(y1);
        return toned * outGain;
    }

private:
    inline float processCore(float x, int type, float g) noexcept
    {
        float s = preHp.process(x);
        s = preMid.process(s);

        float shaped = 0.0f;
        switch (type)
        {
            case 0: // Green OD: smooth soft-diode TS808 overdrive + clean blend
            {
                const float drive = 1.4f + g * 16.0f;
                const float clipped = std::tanh(s * drive) * 0.84f;
                shaped = 0.74f * clipped + 0.26f * s;
                break;
            }
            case 1: // Blues Drive: warm transparent asymmetric breakup
            {
                const float drive = 1.2f + g * 12.0f;
                const float d = s * drive + 0.10f * g;
                shaped = (d >= 0.0f)
                    ? std::tanh(d * 0.88f)
                    : (std::tanh(d * 1.14f) * 0.88f);
                shaped *= 0.84f;
                break;
            }
            case 2: // Rodent Distortion: smooth-knee slew-limited hard clip (thick, never fizzy)
            {
                const float drive = 2.4f + g * 28.0f;
                const float d = s * drive;
                shaped = std::tanh(d * 1.15f) * 0.72f + (d / (1.0f + std::abs(d))) * 0.28f;
                shaped *= 0.76f;
                break;
            }
            case 3: // Vintage Fuzz: germanium-style wooly warm sustain
            {
                const float drive = 3.2f + g * 38.0f;
                const float d = s * drive;
                const float biased = d + 0.24f * std::abs(d) * g;
                shaped = std::tanh(biased * 0.92f) - 0.10f * std::tanh(biased * 1.8f);
                shaped *= 0.78f;
                break;
            }
            case 4: // Unicorn dirty path (germanium diodes)
            {
                const float drive = 1.4f + g * g * 20.0f + g * 6.0f;
                const float pushed = s * drive;
                const float pos = std::tanh(pushed * 1.02f) * 0.78f + 0.22f * (pushed / (1.0f + std::abs(pushed)));
                const float neg = std::tanh(pushed * 0.90f) * 0.80f + 0.20f * (pushed / (1.0f + std::abs(pushed)));
                shaped = (pushed >= 0.0f) ? pos : neg;
                break;
            }
            default: // 5: Octave Fuzz (Octavia full-wave octave-up + touch-sensitive Fuzz Face)
            {
                const float fuzzDrive = 2.4f + g * 32.0f;
                const float ffRaw = s * fuzzDrive;
                const float ffClipped = (ffRaw >= 0.0f)
                    ? std::tanh(ffRaw * 1.10f)
                    : (std::tanh(ffRaw * 0.88f) * 0.92f);

                const float octIn = octPreBand.process(s) * (2.0f + g * 18.0f);
                const float rectified = octDcBlocker.process(std::abs(std::tanh(octIn)));
                const float octaveMix = 0.26f + 0.48f * g;
                shaped = (ffClipped * 0.74f + rectified * octaveMix * 0.82f) * 0.82f;
                break;
            }
        }

        return dcBlocker.process(shaped);
    }

    void updateFilters(int type, float tonePct, bool force) noexcept
    {
        if (!force && type == lastType && std::abs(tonePct - lastTone) < 0.1f)
            return;

        lastType = type;
        lastTone = tonePct;
        const double osRate = sampleRate * 2.0;
        const float t = std::clamp(tonePct, 0.0f, 100.0f) * 0.01f;

        switch (type)
        {
            case 0: // Green OD
                preHp.setHighPass(osRate, 320.0, 0.707);
                preMid.setPeaking(osRate, 720.0, 0.85, 5.0);
                postTone.setLowPass(sampleRate, 1400.0 + t * 4400.0, 0.72);
                break;
            case 1: // Blues Drive
                preHp.setHighPass(osRate, 110.0, 0.707);
                preMid.setPeaking(osRate, 920.0, 0.7, 1.8);
                postTone.setHighShelf(sampleRate, 1800.0, 0.75, (t - 0.5f) * 9.0f);
                break;
            case 2: // Rodent Distortion
                preHp.setHighPass(osRate, 180.0, 0.707);
                preMid.setPeaking(osRate, 1050.0, 0.9, 3.6);
                postTone.setLowPass(sampleRate, 1150.0 + t * 4800.0, 0.80);
                break;
            case 3: // Vintage Fuzz
                preHp.setHighPass(osRate, 75.0, 0.707);
                preMid.setPeaking(osRate, 420.0, 0.75, 3.2);
                postTone.setLowPass(sampleRate, 950.0 + t * 3800.0, 0.75);
                break;
            case 4: // Unicorn (Centaur-style upper-mid push + active 2.2 kHz treble shelf)
                preHp.setHighPass(osRate, 380.0, 0.707);
                preMid.setPeaking(osRate, 1050.0, 0.95, 5.5);
                postTone.setHighShelf(sampleRate, 2200.0, 0.72, (t - 0.45f) * 12.0f);
                break;
            default: // 5: Octave Fuzz
                preHp.setHighPass(osRate, 95.0, 0.707);
                preMid.setPeaking(osRate, 880.0, 0.85, 3.8);
                postTone.setLowPass(sampleRate, 1500.0 + t * 4400.0, 0.75);
                break;
        }
    }

    double sampleRate = 48000.0;
    int lastType = -1;
    float lastTone = -1.0f;
    float prevIn = 0.0f;
    Biquad preHp;
    Biquad preMid;
    Biquad postTone;
    Biquad cleanWarmth;
    Biquad octPreBand;
    Biquad aaDownLp;
    DcBlocker dcBlocker;
    DcBlocker octDcBlocker;
};

} // namespace openrig::dsp
