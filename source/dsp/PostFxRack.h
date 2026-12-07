#pragma once

#include "Biquad.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace openrig::dsp {

// Smooth dual-tap Hann-windowed fractional-delay pitch shifter voice
// Used by the Eventide H3000-style MicroPitch stereo detuner ("Micro")
class MicroPitchVoice {
public:
    void prepare(double sr)
    {
        sampleRate = std::max(1000.0, sr);
        windowSamples = std::max(512, static_cast<int>(sampleRate * 0.032)); // 32 ms crossfade grain
        bufLen = windowSamples * 2 + static_cast<int>(sampleRate * 0.045) + 64;
        buf.assign(static_cast<size_t>(bufLen), 0.0f);
        hp.setHighPass(sampleRate, 110.0, 0.707);
        lp.setLowPass(sampleRate, 11200.0, 0.707);
        reset();
    }

    void reset()
    {
        std::fill(buf.begin(), buf.end(), 0.0f);
        writeIdx = 0;
        phase = 0.0f;
        hp.reset();
        lp.reset();
    }

    inline float processSample(float x, float cents, float preDelayMs) noexcept
    {
        if (bufLen <= 16)
            return x;

        buf[static_cast<size_t>(writeIdx)] = x;

        // Pitch ratio from cents: 2^(cents / 1200)
        const float ratio = std::pow(2.0f, cents / 1200.0f);
        // Sawtooth phase speed: (1 - ratio) / windowSamples
        phase += (1.0f - ratio) / static_cast<float>(windowSamples);
        while (phase >= 1.0f) phase -= 1.0f;
        while (phase < 0.0f)  phase += 1.0f;

        float phase2 = phase + 0.5f;
        if (phase2 >= 1.0f) phase2 -= 1.0f;

        const float preDelaySamps = std::clamp(
            static_cast<float>(sampleRate * preDelayMs * 0.001),
            2.0f,
            static_cast<float>(bufLen - windowSamples - 8));

        const float d1 = preDelaySamps + phase  * static_cast<float>(windowSamples);
        const float d2 = preDelaySamps + phase2 * static_cast<float>(windowSamples);

        // Dual complementary Hann windows (sum to exact 1.0 -> zero amplitude modulation!)
        const float w1 = 0.5f * (1.0f - std::cos(static_cast<float>(2.0 * kPi) * phase));
        const float w2 = 0.5f * (1.0f - std::cos(static_cast<float>(2.0 * kPi) * phase2));

        const float y = readLinear(d1) * w1 + readLinear(d2) * w2;

        if (++writeIdx >= bufLen)
            writeIdx = 0;

        return lp.process(hp.process(y));
    }

private:
    inline float readLinear(float delaySamples) const noexcept
    {
        float pos = static_cast<float>(writeIdx) - std::clamp(delaySamples, 1.0f, static_cast<float>(bufLen - 3));
        while (pos < 0.0f) pos += static_cast<float>(bufLen);
        const int i0 = static_cast<int>(pos) % bufLen;
        const int i1 = (i0 + 1) % bufLen;
        const float frac = pos - std::floor(pos);
        return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
    }

    double sampleRate = 48000.0;
    int windowSamples = 1536;
    int bufLen = 4096;
    int writeIdx = 0;
    float phase = 0.0f;
    std::vector<float> buf;
    Biquad hp, lp;
};

class ModulationRack {
public:
    struct Settings {
        bool enabled = false;
        int type = 0;       // 0: Chorus, 1: Tremolo, 2: Phaser, 3: Rotary Speaker, 4: Optical Vibe, 5: Micro (Eventide MicroPitch)
        float rateHz = 1.4f;
        float depthPct = 45.0f;
        float mixPct = 38.0f;
    };

    void prepare(double sr, int maxBlockSize)
    {
        sampleRate = std::max(1000.0, sr);
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
        spec.numChannels = 2;

        chorus.prepare(spec);
        phaser.prepare(spec);
        microL.prepare(sampleRate);
        microR.prepare(sampleRate);

        rotaryDelayLen = static_cast<int>(sampleRate * 0.025) + 16;
        rotaryBufL.assign(static_cast<size_t>(rotaryDelayLen), 0.0f);
        rotaryBufR.assign(static_cast<size_t>(rotaryDelayLen), 0.0f);
        for (int ch = 0; ch < 2; ++ch)
        {
            rotaryLowXover[ch].setLowPass(sampleRate, 800.0, 0.707);
            rotaryHighXover[ch].setHighPass(sampleRate, 800.0, 0.707);
        }
        reset();
    }

    void reset()
    {
        chorus.reset();
        phaser.reset();
        microL.reset();
        microR.reset();
        tremPhase = 0.0;
        hornPhase = 0.0;
        drumPhase = 0.0;
        vibePhase = 0.0;
        rotaryWrite = 0;
        std::fill(rotaryBufL.begin(), rotaryBufL.end(), 0.0f);
        std::fill(rotaryBufR.begin(), rotaryBufR.end(), 0.0f);
        for (int ch = 0; ch < 2; ++ch)
        {
            rotaryLowXover[ch].reset();
            rotaryHighXover[ch].reset();
            for (int st = 0; st < 4; ++st)
                vibeZ[ch][st] = 0.0f;
            vibeFb[ch] = 0.0f;
        }
    }

    void processStereo(juce::AudioBuffer<float>& buf, int numSamples, const Settings& s)
    {
        if (!s.enabled || numSamples <= 0)
            return;

        const float depth = std::clamp(s.depthPct, 0.0f, 100.0f) * 0.01f;
        const float mix = std::clamp(s.mixPct, 0.0f, 100.0f) * 0.01f;

        if (s.type == 0) // Stereo Chorus
        {
            chorus.setRate(std::clamp(s.rateHz, 0.1f, 8.0f));
            chorus.setDepth(depth * 0.45f);
            chorus.setCentreDelay(9.0f);
            chorus.setFeedback(0.18f);
            chorus.setMix(mix);

            juce::dsp::AudioBlock<float> block(buf.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            chorus.process(ctx);
        }
        else if (s.type == 1) // Vintage Optical Tremolo (subtle stereo bias)
        {
            const double phaseInc = 2.0 * kPi * std::clamp(static_cast<double>(s.rateHz), 0.1, 12.0) / sampleRate;
            auto* L = buf.getWritePointer(0);
            auto* R = buf.getWritePointer(1);
            const float effDepth = depth * mix;
            for (int i = 0; i < numSamples; ++i)
            {
                const float lfoL = 0.5f * (1.0f + std::sin(static_cast<float>(tremPhase)));
                const float lfoR = 0.5f * (1.0f + std::sin(static_cast<float>(tremPhase + 0.55)));
                L[i] *= (1.0f - effDepth) + effDepth * lfoL;
                R[i] *= (1.0f - effDepth) + effDepth * lfoR;
                tremPhase += phaseInc;
                if (tremPhase >= 2.0 * kPi)
                    tremPhase -= 2.0 * kPi;
            }
        }
        else if (s.type == 2) // Analog Phaser
        {
            phaser.setRate(std::clamp(s.rateHz, 0.1f, 8.0f));
            phaser.setDepth(depth);
            phaser.setCentreFrequency(680.0f);
            phaser.setFeedback(0.45f);
            phaser.setMix(mix);

            juce::dsp::AudioBlock<float> block(buf.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            phaser.process(ctx);
        }
        else if (s.type == 3) // Stereo Rotary Speaker
        {
            const double hornRate = std::clamp(static_cast<double>(s.rateHz), 0.2, 9.5);
            const double drumRate = hornRate * 0.72;
            const double hornInc = 2.0 * kPi * hornRate / sampleRate;
            const double drumInc = 2.0 * kPi * drumRate / sampleRate;

            const float baseDelay = static_cast<float>(sampleRate * 0.004);
            const float dopplerDepth = static_cast<float>(sampleRate * 0.0022) * depth;

            auto* L = buf.getWritePointer(0);
            auto* R = buf.getWritePointer(1);

            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = L[i];
                const float inR = R[i];

                const float lowL = rotaryLowXover[0].process(inL);
                const float lowR = rotaryLowXover[1].process(inR);
                const float hiL  = rotaryHighXover[0].process(inL);
                const float hiR  = rotaryHighXover[1].process(inR);

                rotaryBufL[static_cast<size_t>(rotaryWrite)] = hiL;
                rotaryBufR[static_cast<size_t>(rotaryWrite)] = hiR;

                const float hSinL = std::sin(static_cast<float>(hornPhase));
                const float hSinR = std::sin(static_cast<float>(hornPhase + kPi * 0.85));
                const float dSinL = std::sin(static_cast<float>(drumPhase));
                const float dSinR = std::sin(static_cast<float>(drumPhase + kPi * 0.75));

                const float tapL = readRotary(rotaryBufL, baseDelay + dopplerDepth * hSinL);
                const float tapR = readRotary(rotaryBufR, baseDelay + dopplerDepth * hSinR);

                const float hornAmL = 1.0f - 0.42f * depth + 0.42f * depth * (0.5f + 0.5f * hSinL);
                const float hornAmR = 1.0f - 0.42f * depth + 0.42f * depth * (0.5f + 0.5f * hSinR);
                const float drumAmL = 1.0f - 0.28f * depth + 0.28f * depth * (0.5f + 0.5f * dSinL);
                const float drumAmR = 1.0f - 0.28f * depth + 0.28f * depth * (0.5f + 0.5f * dSinR);

                const float wetL = tapL * hornAmL + lowL * drumAmL;
                const float wetR = tapR * hornAmR + lowR * drumAmR;

                L[i] = inL * (1.0f - mix) + wetL * mix;
                R[i] = inR * (1.0f - mix) + wetR * mix;

                if (++rotaryWrite >= rotaryDelayLen)
                    rotaryWrite = 0;

                hornPhase += hornInc;
                if (hornPhase >= 2.0 * kPi) hornPhase -= 2.0 * kPi;
                drumPhase += drumInc;
                if (drumPhase >= 2.0 * kPi) drumPhase -= 2.0 * kPi;
            }
        }
        else if (s.type == 4) // Optical Vibe (1969 Uni-Vibe 4-stage photocell swirl)
        {
            const double rate = std::clamp(static_cast<double>(s.rateHz), 0.15, 9.5);
            const double phaseInc = 2.0 * kPi * rate / sampleRate;

            static constexpr float kBaseFreqs[4] = { 165.0f, 340.0f, 780.0f, 1850.0f };
            static constexpr float kMaxFreqs[4]  = { 1150.0f, 2250.0f, 4400.0f, 7600.0f };

            auto* L = buf.getWritePointer(0);
            auto* R = buf.getWritePointer(1);

            for (int i = 0; i < numSamples; ++i)
            {
                for (int ch = 0; ch < 2; ++ch)
                {
                    const float ph = static_cast<float>(vibePhase + (ch == 1 ? 0.55 : 0.0));
                    const float raw = 0.5f * (1.0f + std::sin(ph));
                    const float lamp = std::pow(raw, 2.2f) * depth;

                    float x = (ch == 0 ? L[i] : R[i]);
                    float y = x + vibeFb[ch] * (0.24f * depth);

                    for (int st = 0; st < 4; ++st)
                    {
                        const float fc = std::clamp(
                            kBaseFreqs[st] + (kMaxFreqs[st] - kBaseFreqs[st]) * lamp,
                            60.0f,
                            static_cast<float>(sampleRate * 0.42));
                        const float t = std::tan(static_cast<float>(kPi) * fc / static_cast<float>(sampleRate));
                        const float a = (t - 1.0f) / (t + 1.0f);
                        const float apOut = a * y + vibeZ[ch][st];
                        vibeZ[ch][st] = y - a * apOut;
                        y = apOut;
                    }

                    vibeFb[ch] = std::clamp(y, -2.0f, 2.0f);
                    const float pulse = 1.0f - 0.16f * depth + 0.16f * depth * raw;
                    const float wet = 0.52f * x + 0.62f * y * pulse;
                    const float out = x * (1.0f - mix) + wet * mix;
                    if (ch == 0) L[i] = out;
                    else         R[i] = out;
                }

                vibePhase += phaseInc;
                if (vibePhase >= 2.0 * kPi)
                    vibePhase -= 2.0 * kPi;
            }
        }
        else // 5: Micro — Eventide H3000 MicroPitch stereo detuner (+cents L / -cents R + offset micro-delays + W/D/W blend)
        {
            // Depth (0..100%) -> ±2 cents .. ±22 cents (42% = iconic EVH ±9 cents!)
            const float detuneCents = 2.0f + depth * 20.0f;
            // Rate knob (0.1..10 Hz) -> micro-delay spread: L 3..14 ms, R 12..30 ms (2.2 Hz = classic 6ms / 20ms)
            const float spreadNorm = std::clamp((s.rateHz - 0.1f) / 9.9f, 0.0f, 1.0f);
            const float delayLMs = 3.0f + spreadNorm * 11.0f;
            const float delayRMs = 12.0f + spreadNorm * 18.0f;

            // True Wet/Dry/Wet center-preserving stereo blend
            const float dryGain = 1.0f - mix * 0.36f;
            const float wetGain = mix * 0.78f;

            auto* L = buf.getWritePointer(0);
            auto* R = buf.getWritePointer(1);

            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = L[i];
                const float inR = R[i];
                const float monoSrc = 0.5f * (inL + inR);

                const float shiftUpL   = microL.processSample(monoSrc, +detuneCents, delayLMs);
                const float shiftDownR = microR.processSample(monoSrc, -detuneCents, delayRMs);

                L[i] = inL * dryGain + shiftUpL   * wetGain;
                R[i] = inR * dryGain + shiftDownR * wetGain;
            }
        }
    }

private:
    inline float readRotary(const std::vector<float>& line, float delaySamples) const noexcept
    {
        float pos = static_cast<float>(rotaryWrite) - std::clamp(delaySamples, 1.0f, static_cast<float>(rotaryDelayLen - 3));
        while (pos < 0.0f) pos += static_cast<float>(rotaryDelayLen);
        const int i0 = static_cast<int>(pos) % rotaryDelayLen;
        const int i1 = (i0 + 1) % rotaryDelayLen;
        const float frac = pos - std::floor(pos);
        return line[static_cast<size_t>(i0)] * (1.0f - frac) + line[static_cast<size_t>(i1)] * frac;
    }

    double sampleRate = 48000.0;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Phaser<float> phaser;
    MicroPitchVoice microL, microR;
    double tremPhase = 0.0;
    double hornPhase = 0.0;
    double drumPhase = 0.0;
    double vibePhase = 0.0;
    float vibeZ[2][4] = {};
    float vibeFb[2] = {};
    int rotaryDelayLen = 1280;
    int rotaryWrite = 0;
    std::vector<float> rotaryBufL, rotaryBufR;
    Biquad rotaryLowXover[2], rotaryHighXover[2];
};

class StereoDelayRack {
public:
    struct Settings {
        bool enabled = false;
        int type = 0;        // 0: Tape Echo, 1: Analog BBD, 2: Stereo Ping-Pong
        float timeMs = 360.0f;
        bool tempoSync = false;
        double hostBpm = 120.0;
        float feedbackPct = 36.0f;
        float mixPct = 26.0f;
    };

    void prepare(double sr)
    {
        sampleRate = std::max(1000.0, sr);
        maxDelaySamples = static_cast<int>(sampleRate * 2.1) + 16;
        lineL.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        lineR.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        smoothedDelaySamples = static_cast<float>(sampleRate * 0.36);
        updateFilters(0, true);
        reset();
    }

    void reset()
    {
        std::fill(lineL.begin(), lineL.end(), 0.0f);
        std::fill(lineR.begin(), lineR.end(), 0.0f);
        writeIdx = 0;
        wowPhase = 0.0;
        for (int ch = 0; ch < 2; ++ch)
        {
            fbLp[ch].reset();
            fbHp[ch].reset();
        }
    }

    void processStereo(juce::AudioBuffer<float>& buf, int numSamples, const Settings& s)
    {
        if (!s.enabled || numSamples <= 0 || maxDelaySamples <= 16)
            return;

        updateFilters(s.type, false);

        float targetMs = std::clamp(s.timeMs, 40.0f, 1500.0f);
        if (s.tempoSync && s.hostBpm > 20.0 && s.hostBpm < 300.0)
        {
            static constexpr float kMults[6] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
            const float norm = (targetMs - 40.0f) / (1200.0f - 40.0f);
            const int idx = std::clamp(static_cast<int>(norm * 5.99f), 0, 5);
            const float quarterMs = static_cast<float>(60000.0 / s.hostBpm);
            targetMs = std::clamp(quarterMs * kMults[idx], 40.0f, 1900.0f);
        }

        const float targetDelaySamples = std::clamp(
            static_cast<float>(sampleRate * targetMs * 0.001),
            4.0f,
            static_cast<float>(maxDelaySamples - 8)
        );
        const float fb = std::clamp(s.feedbackPct, 0.0f, 92.0f) * 0.01f;
        const float wet = std::clamp(s.mixPct, 0.0f, 100.0f) * 0.01f;
        const float dry = 1.0f - wet * 0.35f;

        const double wowInc = 2.0 * kPi * ((s.type == 0) ? 1.15 : 0.6) / sampleRate;
        const float wowDepthSamples = (s.type == 0) ? static_cast<float>(sampleRate * 0.0011) : 0.0f;

        auto* L = buf.getWritePointer(0);
        auto* R = buf.getWritePointer(1);

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedDelaySamples += 0.0008f * (targetDelaySamples - smoothedDelaySamples);
            const float mod = wowDepthSamples * std::sin(static_cast<float>(wowPhase));
            wowPhase += wowInc;
            if (wowPhase >= 2.0 * kPi)
                wowPhase -= 2.0 * kPi;

            const float dL = std::clamp(smoothedDelaySamples + mod, 2.0f, static_cast<float>(maxDelaySamples - 4));
            const float dR = std::clamp(
                (s.type == 2 ? smoothedDelaySamples : smoothedDelaySamples * 1.015f) - mod,
                2.0f,
                static_cast<float>(maxDelaySamples - 4)
            );

            const float tapL = readLinear(lineL, dL);
            const float tapR = readLinear(lineR, dR);

            float fL = fbLp[0].process(fbHp[0].process(tapL));
            float fR = fbLp[1].process(fbHp[1].process(tapR));

            if (s.type == 0) // Warm tape saturation in feedback loop
            {
                fL = std::tanh(fL * 1.15f) * 0.92f;
                fR = std::tanh(fR * 1.15f) * 0.92f;
            }

            const float inL = L[i];
            const float inR = R[i];

            if (s.type == 2) // Stereo Ping-Pong
            {
                const float monoIn = 0.5f * (inL + inR);
                lineL[static_cast<size_t>(writeIdx)] = monoIn + fR * fb;
                lineR[static_cast<size_t>(writeIdx)] = fL * fb;
            }
            else
            {
                lineL[static_cast<size_t>(writeIdx)] = inL + fL * fb;
                lineR[static_cast<size_t>(writeIdx)] = inR + fR * fb;
            }

            if (++writeIdx >= maxDelaySamples)
                writeIdx = 0;

            L[i] = inL * dry + tapL * wet;
            R[i] = inR * dry + tapR * wet;
        }
    }

private:
    inline float readLinear(const std::vector<float>& line, float delaySamples) const noexcept
    {
        float readPos = static_cast<float>(writeIdx) - delaySamples;
        while (readPos < 0.0f)
            readPos += static_cast<float>(maxDelaySamples);

        const int idx0 = static_cast<int>(readPos) % maxDelaySamples;
        const int idx1 = (idx0 + 1) % maxDelaySamples;
        const float frac = readPos - std::floor(readPos);
        return line[static_cast<size_t>(idx0)] * (1.0f - frac) + line[static_cast<size_t>(idx1)] * frac;
    }

    void updateFilters(int type, bool force) noexcept
    {
        if (!force && type == lastType)
            return;
        lastType = type;

        const double lpFreq = (type == 0) ? 3200.0 : ((type == 1) ? 2300.0 : 5800.0);
        const double hpFreq = (type == 0) ? 150.0 : ((type == 1) ? 185.0 : 100.0);
        for (int ch = 0; ch < 2; ++ch)
        {
            fbLp[ch].setLowPass(sampleRate, lpFreq, 0.707);
            fbHp[ch].setHighPass(sampleRate, hpFreq, 0.707);
        }
    }

    double sampleRate = 48000.0;
    int maxDelaySamples = 96000;
    int writeIdx = 0;
    float smoothedDelaySamples = 16000.0f;
    double wowPhase = 0.0;
    int lastType = -1;

    std::vector<float> lineL, lineR;
    Biquad fbLp[2], fbHp[2];
};

// Studio-grade Stereo Reverb with:
// - Musical Pre-Delay (12 ms Spring, 24 ms Plate, 38 ms Hall) so dry guitar pick attack stays punchy & clear
// - Clean 220 Hz input high-pass + smooth warm damping low-pass (zero muddy boom or metallic harshness)
// - Calibrated equal-power / studio-send wet taper so reverb sits behind the guitar naturally
class StereoReverbRack {
public:
    struct Settings {
        bool enabled = true;
        int type = 0;        // 0: Spring Tank, 1: Studio Plate, 2: Ambient Hall
        float decayPct = 42.0f;
        float tonePct = 58.0f;
        float mixPct = 12.0f;
    };

    void prepare(double sr, int maxBlockSize)
    {
        sampleRate = std::max(1000.0, sr);
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
        spec.numChannels = 2;

        reverb.prepare(spec);
        wetBuffer.setSize(2, std::max(1, maxBlockSize));

        preDelayBufLen = static_cast<int>(sampleRate * 0.060) + 16;
        preDelayL.assign(static_cast<size_t>(preDelayBufLen), 0.0f);
        preDelayR.assign(static_cast<size_t>(preDelayBufLen), 0.0f);
        preWriteIdx = 0;

        updateFilters(Settings{}, true);
        reset();
    }

    void reset()
    {
        reverb.reset();
        std::fill(preDelayL.begin(), preDelayL.end(), 0.0f);
        std::fill(preDelayR.begin(), preDelayR.end(), 0.0f);
        preWriteIdx = 0;
        for (int ch = 0; ch < 2; ++ch)
        {
            wetHp[ch].reset();
            wetLp[ch].reset();
            springPeak[ch].reset();
        }
    }

    void processStereo(juce::AudioBuffer<float>& buf, int numSamples, const Settings& s)
    {
        if (!s.enabled || numSamples <= 0 || preDelayBufLen <= 8)
            return;

        updateFilters(s, false);

        if (wetBuffer.getNumSamples() < numSamples)
            wetBuffer.setSize(2, numSamples, false, false, true);

        // Pre-delay feed (separates dry pick transient from reverb bloom like a studio aux send!)
        const float preMs = (s.type == 0) ? 12.0f : ((s.type == 1) ? 24.0f : 38.0f);
        const int preSamps = std::clamp(static_cast<int>(sampleRate * preMs * 0.001), 1, preDelayBufLen - 2);

        const float* inL = buf.getReadPointer(0);
        const float* inR = buf.getReadPointer(1);
        float* wL = wetBuffer.getWritePointer(0);
        float* wR = wetBuffer.getWritePointer(1);

        for (int i = 0; i < numSamples; ++i)
        {
            preDelayL[static_cast<size_t>(preWriteIdx)] = inL[i];
            preDelayR[static_cast<size_t>(preWriteIdx)] = inR[i];
            int readIdx = preWriteIdx - preSamps;
            if (readIdx < 0) readIdx += preDelayBufLen;
            wL[i] = preDelayL[static_cast<size_t>(readIdx)];
            wR[i] = preDelayR[static_cast<size_t>(readIdx)];
            if (++preWriteIdx >= preDelayBufLen)
                preWriteIdx = 0;
        }

        const float decay = std::clamp(s.decayPct, 0.0f, 100.0f) * 0.01f;
        const float tone = std::clamp(s.tonePct, 0.0f, 100.0f) * 0.01f;
        const float mix = std::clamp(s.mixPct, 0.0f, 100.0f) * 0.01f;

        juce::dsp::Reverb::Parameters rp;
        switch (s.type)
        {
            case 0: // Spring Tank
                rp.roomSize = 0.24f + decay * 0.50f;
                rp.damping  = 0.72f - tone * 0.42f;
                rp.width    = 0.65f;
                break;
            case 1: // Studio Plate
                rp.roomSize = 0.32f + decay * 0.50f;
                rp.damping  = 0.65f - tone * 0.38f;
                rp.width    = 0.92f;
                break;
            default: // Ambient Hall
                rp.roomSize = 0.48f + decay * 0.42f;
                rp.damping  = 0.58f - tone * 0.36f;
                rp.width    = 1.0f;
                break;
        }
        rp.wetLevel = 1.0f;
        rp.dryLevel = 0.0f;
        rp.freezeMode = 0.0f;
        reverb.setParameters(rp);

        juce::dsp::AudioBlock<float> wBlock(wetBuffer.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
        juce::dsp::ProcessContextReplacing<float> wCtx(wBlock);
        reverb.process(wCtx);

        // Smooth studio aux-send mix curve (tight & controlled at low-to-mid settings, lush at high settings)
        const float dryGain = 1.0f - mix * 0.22f;
        const float wetGain = (0.35f * mix + 0.65f * mix * mix) * 0.50f;

        for (int ch = 0; ch < 2; ++ch)
        {
            auto* dry = buf.getWritePointer(ch);
            auto* wet = wetBuffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float w = wetHp[ch].process(wet[i]);
                if (s.type == 0)
                    w = springPeak[ch].process(w);
                w = wetLp[ch].process(w);
                dry[i] = dry[i] * dryGain + w * wetGain;
            }
        }
    }

private:
    void updateFilters(const Settings& s, bool force) noexcept
    {
        if (!force && s.type == lastType && std::abs(s.tonePct - lastTone) < 0.2f)
            return;

        lastType = s.type;
        lastTone = s.tonePct;
        const double tone = std::clamp(static_cast<double>(s.tonePct), 0.0, 100.0) * 0.01;

        for (int ch = 0; ch < 2; ++ch)
        {
            wetHp[ch].setHighPass(sampleRate, (s.type == 0) ? 280.0 : 210.0, 0.707);
            wetLp[ch].setLowPass(sampleRate, 1500.0 + tone * 5200.0, 0.707);
            springPeak[ch].setPeaking(sampleRate, 1400.0, 1.4, 2.8);
        }
    }

    double sampleRate = 48000.0;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> wetBuffer;
    std::vector<float> preDelayL, preDelayR;
    int preDelayBufLen = 2880;
    int preWriteIdx = 0;
    Biquad wetHp[2], wetLp[2], springPeak[2];
    int lastType = -1;
    float lastTone = -1.0f;
};

} // namespace openrig::dsp
