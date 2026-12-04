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
            const float boostGain = std::pow(10.0f, (sustain * 14.0f) / 20.0f);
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
            // Input drive simulates pushing the 1176 Input attenuator (4:1 -> 20:1 "all-buttons" punch)
            const float inputDrive = std::pow(10.0f, (sustain * 18.0f) / 20.0f);
            const float driven = x * inputDrive;

            // Feedback-weighted detector (hybrid feed-forward + feedback for authentic FET grab)
            const float detIn = std::max(std::abs(driven), std::abs(fetFeedback) * 0.65f) + 1e-9f;
            const float cFast = (detIn > fetPeakEnv) ? fetFastAtt : fetFastRel;
            fetPeakEnv = cFast * fetPeakEnv + (1.0f - cFast) * detIn;

            // Program-dependent release envelope tracks sustained energy
            const float cSlow = (detIn > fetSlowEnv) ? fetFastAtt : fetSlowRel;
            fetSlowEnv = cSlow * fetSlowEnv + (1.0f - cSlow) * detIn;

            const float envComb = 0.72f * fetPeakEnv + 0.28f * fetSlowEnv;
            const float envDb = 20.0f * std::log10(envComb);

            // Fixed-threshold FET topology (-16 dBFS) with ratio scaling 4:1 -> 20:1 + soft knee
            constexpr float threshDb = -16.0f;
            constexpr float kneeDb = 6.0f;
            const float ratio = 4.0f + sustain * sustain * 16.0f; // 4:1 up to 20:1 all-buttons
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

            // Subtle JFET + output transformer asymmetric harmonic color (stronger in all-buttons zone)
            const float xfmrDrive = 0.35f + sustain * 0.95f;
            y = (std::tanh((y * xfmrDrive) + 0.05f * sustain) - std::tanh(0.05f * sustain)) / xfmrDrive;
            y = fetDc.process(y);
            y = fetPresence.process(y);

            // Compensate input push so level stays consistent across Sustain sweep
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
        const float makeupDb = sustain * ((mode == 0) ? 8.5f : 11.0f);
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

// Slot 2:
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
        dcBlocker.prepare(sampleRate);
        octDcBlocker.prepare(sampleRate);
        cleanWarmth.reset();
        cleanWarmth.setPeaking(sampleRate, 420.0, 0.75, 1.8);
        octPreBand.reset();
        octPreBand.setLowPass(sampleRate, 1650.0, 0.707);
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
        dcBlocker.reset();
        octDcBlocker.reset();
    }

    void updateParameters(int type, float tonePct) noexcept
    {
        updateFilters(type, tonePct, false);
    }

    inline float processSample(float x, bool enabled, int type, float gainPct, float levelDb) noexcept
    {
        if (!enabled)
            return x;

        const float g = std::clamp(gainPct, 0.0f, 100.0f) * 0.01f;
        const float outGain = std::pow(10.0f, levelDb / 20.0f);

        if (type == 4) // Unicorn: Centaur-style dual-gang clean boost + germanium hard-clipped overdrive
        {
            // Buffered clean path (tapers gracefully as Gain increases, preserving pick transient clarity)
            const float cleanMix = (1.0f - 0.68f * g) * (1.15f + 0.55f * (1.0f - g));
            const float cleanPath = cleanWarmth.process(x) * cleanMix;

            // High-headroom (+18V charge-pump) dirty path: 380 Hz HP + 1.05 kHz upper-mid focus -> germanium diodes
            float d = preHp.process(x);
            d = preMid.process(d);
            const float drive = 1.4f + g * g * 28.0f + g * 8.0f;
            const float pushed = d * drive;

            // Asymmetric germanium diode clipping (0.35V soft knee into crisp harmonic ceiling)
            const float pos = std::tanh(pushed * 1.05f) * 0.72f + 0.28f * std::clamp(pushed * 0.75f, -0.95f, 0.95f);
            const float neg = std::tanh(pushed * 0.92f) * 0.76f + 0.24f * std::clamp(pushed * 0.70f, -0.95f, 0.95f);
            const float clipped = (pushed >= 0.0f) ? pos : neg;
            const float dirtyMix = 0.22f + 0.95f * g;

            // Sum clean + clipped paths into active Baxandall treble shelf
            float summed = dcBlocker.process(cleanPath + clipped * dirtyMix * 0.72f);
            summed = postTone.process(summed);
            // Gentle 18V charge-pump headroom ceiling
            summed = std::tanh(summed * 0.62f) / 0.62f;
            return summed * outGain;
        }

        if (type == 5) // Octave Fuzz: Octavia full-wave octave-up + touch-sensitive Fuzz Face
        {
            // Touch-sensitive Fuzz Face core (cleans up dynamically when guitar volume is rolled back)
            float f = preHp.process(x);
            f = preMid.process(f);
            const float fuzzDrive = 2.8f + g * 58.0f;
            const float ffRaw = f * fuzzDrive;
            const float ffClipped = (ffRaw >= 0.0f)
                ? std::tanh(ffRaw * 1.15f)
                : (std::tanh(ffRaw * 0.88f) * 0.92f);

            // Octavia full-wave rectifier path (pre-filtered for singing upper-fret octave-up harmonic!)
            const float octIn = octPreBand.process(f) * (2.2f + g * 24.0f);
            const float rectified = octDcBlocker.process(std::abs(std::tanh(octIn)));
            const float octaveMix = 0.28f + 0.52f * g;

            float combined = dcBlocker.process(ffClipped * 0.72f + rectified * octaveMix * 0.85f);
            combined = postTone.process(combined);
            return combined * 0.82f * outGain;
        }

        float s = preHp.process(x);
        s = preMid.process(s);

        float shaped = 0.0f;
        switch (type)
        {
            case 0: // Green OD: mid-focused symmetric soft diode clipping + dry blend
            {
                const float drive = 1.5f + g * 26.0f;
                const float clipped = std::tanh(s * drive) * 0.85f;
                shaped = 0.78f * clipped + 0.22f * s;
                break;
            }
            case 1: // Blues Drive: transparent asymmetric warm breakup
            {
                const float drive = 1.2f + g * 18.0f;
                const float d = s * drive + 0.12f * g;
                shaped = (d >= 0.0f)
                    ? std::tanh(d * 0.9f)
                    : (std::tanh(d * 1.18f) * 0.88f);
                shaped *= 0.85f;
                break;
            }
            case 2: // Rodent Distortion: aggressive hard clip with slew warmth
            {
                const float drive = 3.0f + g * 55.0f;
                const float d = s * drive;
                const float hard = std::clamp(d, -1.0f, 1.0f);
                shaped = 0.65f * hard + 0.35f * std::tanh(d * 0.7f);
                shaped *= 0.72f;
                break;
            }
            default: // Vintage Fuzz: germanium-style wooly bias + octave harmonics
            {
                const float drive = 4.0f + g * 75.0f;
                const float d = s * drive;
                const float biased = d + 0.28f * std::abs(d) * g;
                shaped = std::tanh(biased) - 0.14f * std::tanh(biased * 2.2f);
                shaped *= 0.75f;
                break;
            }
        }

        shaped = dcBlocker.process(shaped);
        shaped = postTone.process(shaped);
        return shaped * outGain;
    }

private:
    void updateFilters(int type, float tonePct, bool force) noexcept
    {
        if (!force && type == lastType && std::abs(tonePct - lastTone) < 0.1f)
            return;

        lastType = type;
        lastTone = tonePct;
        const float t = std::clamp(tonePct, 0.0f, 100.0f) * 0.01f;

        switch (type)
        {
            case 0: // Green OD
                preHp.setHighPass(sampleRate, 320.0, 0.707);
                preMid.setPeaking(sampleRate, 720.0, 0.85, 5.5);
                postTone.setLowPass(sampleRate, 1400.0 + t * 5200.0, 0.72);
                break;
            case 1: // Blues Drive
                preHp.setHighPass(sampleRate, 110.0, 0.707);
                preMid.setPeaking(sampleRate, 950.0, 0.7, 2.0);
                postTone.setHighShelf(sampleRate, 1800.0, 0.75, (t - 0.5f) * 10.0f);
                break;
            case 2: // Rodent Distortion
                preHp.setHighPass(sampleRate, 180.0, 0.707);
                preMid.setPeaking(sampleRate, 1100.0, 0.9, 4.0);
                postTone.setLowPass(sampleRate, 1100.0 + t * 6500.0, 0.85);
                break;
            case 3: // Vintage Fuzz
                preHp.setHighPass(sampleRate, 75.0, 0.707);
                preMid.setPeaking(sampleRate, 420.0, 0.75, 3.5);
                postTone.setLowPass(sampleRate, 950.0 + t * 4800.0, 0.75);
                break;
            case 4: // Unicorn (Centaur-style upper-mid push + active 2.2 kHz treble shelf)
                preHp.setHighPass(sampleRate, 380.0, 0.707);
                preMid.setPeaking(sampleRate, 1050.0, 0.95, 6.0);
                postTone.setHighShelf(sampleRate, 2200.0, 0.72, (t - 0.45f) * 14.0f);
                break;
            default: // 5: Octave Fuzz (vocal upper-midrange Hendrix octave fuzz voicing)
                preHp.setHighPass(sampleRate, 95.0, 0.707);
                preMid.setPeaking(sampleRate, 880.0, 0.85, 4.2);
                postTone.setLowPass(sampleRate, 1600.0 + t * 5600.0, 0.75);
                break;
        }
    }

    double sampleRate = 48000.0;
    int lastType = -1;
    float lastTone = -1.0f;
    Biquad preHp;
    Biquad preMid;
    Biquad postTone;
    Biquad cleanWarmth;
    Biquad octPreBand;
    DcBlocker dcBlocker;
    DcBlocker octDcBlocker;
};

} // namespace openrig::dsp
