#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <juce_core/juce_core.h>

namespace openrig::dsp {

struct TunerReading {
    float frequencyHz = 0.0f;
    float cents = 0.0f;
    int midiNote = -1;
    bool valid = false;

    juce::String getNoteName() const
    {
        if (!valid || midiNote < 0)
            return "--";
        static constexpr const char* kNames[12] = {
            "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
        };
        const int pitchClass = midiNote % 12;
        const int octave = (midiNote / 12) - 1;
        return juce::String(kNames[pitchClass]) + juce::String(octave);
    }
};

// Lightweight lock-free YIN pitch detector for guitar input (55 Hz - 1200 Hz).
// Captures samples on the audio thread into a double-buffered window and
// computes pitch on demand from the UI thread (zero heavy work on audio thread).
class ChromaticTuner {
public:
    static constexpr int kWindowSize = 2048;

    void prepare(double sr) noexcept
    {
        sampleRate.store(sr, std::memory_order_relaxed);
        writePos = 0;
        hasNewFrame.store(false, std::memory_order_release);
    }

    inline void pushSample(float sample) noexcept
    {
        if (!active.load(std::memory_order_relaxed))
            return;

        captureBuf[static_cast<size_t>(writePos++)] = sample;
        if (writePos >= kWindowSize)
        {
            writePos = 0;
            if (!readingFlag.load(std::memory_order_acquire))
            {
                analysisBuf = captureBuf;
                hasNewFrame.store(true, std::memory_order_release);
            }
        }
    }

    void setActive(bool shouldBeActive) noexcept
    {
        active.store(shouldBeActive, std::memory_order_relaxed);
    }

    // Safe to call from UI timer or unit tests
    TunerReading analyze() noexcept
    {
        TunerReading result;
        if (!hasNewFrame.load(std::memory_order_acquire))
            return lastReading;

        readingFlag.store(true, std::memory_order_release);
        std::array<float, kWindowSize> buf = analysisBuf;
        hasNewFrame.store(false, std::memory_order_release);
        readingFlag.store(false, std::memory_order_release);

        double rms = 0.0;
        for (float s : buf)
            rms += static_cast<double>(s) * static_cast<double>(s);
        rms = std::sqrt(rms / kWindowSize);

        if (rms < 0.004)
        {
            lastReading = {};
            return lastReading;
        }

        const double sr = sampleRate.load(std::memory_order_relaxed);
        const int half = kWindowSize / 2;
        const int minTau = std::max(2, static_cast<int>(sr / 1200.0));
        const int maxTau = std::min(half - 2, static_cast<int>(sr / 55.0));

        std::array<float, kWindowSize / 2> diff{};
        std::array<float, kWindowSize / 2> cmndf{};
        cmndf[0] = 1.0f;

        float runningSum = 0.0f;
        for (int tau = 1; tau <= maxTau; ++tau)
        {
            float sum = 0.0f;
            for (int i = 0; i < half; ++i)
            {
                const float d = buf[static_cast<size_t>(i)] - buf[static_cast<size_t>(i + tau)];
                sum += d * d;
            }
            diff[static_cast<size_t>(tau)] = sum;
            runningSum += sum;
            cmndf[static_cast<size_t>(tau)] = (runningSum > 1e-12f)
                ? (sum * static_cast<float>(tau) / runningSum)
                : 1.0f;
        }

        constexpr float kThreshold = 0.16f;
        int bestTau = -1;
        for (int tau = minTau; tau <= maxTau; ++tau)
        {
            if (cmndf[static_cast<size_t>(tau)] < kThreshold)
            {
                while (tau + 1 <= maxTau && cmndf[static_cast<size_t>(tau + 1)] < cmndf[static_cast<size_t>(tau)])
                    ++tau;
                bestTau = tau;
                break;
            }
        }

        if (bestTau < 0)
        {
            float minVal = 1.0f;
            for (int tau = minTau; tau <= maxTau; ++tau)
            {
                if (cmndf[static_cast<size_t>(tau)] < minVal)
                {
                    minVal = cmndf[static_cast<size_t>(tau)];
                    bestTau = tau;
                }
            }
            if (minVal > 0.28f)
                bestTau = -1;
        }

        if (bestTau > minTau && bestTau < maxTau)
        {
            // Parabolic interpolation around bestTau
            const float s0 = cmndf[static_cast<size_t>(bestTau - 1)];
            const float s1 = cmndf[static_cast<size_t>(bestTau)];
            const float s2 = cmndf[static_cast<size_t>(bestTau + 1)];
            const float denom = 2.0f * (s0 - 2.0f * s1 + s2);
            float refinedTau = static_cast<float>(bestTau);
            if (std::abs(denom) > 1e-9f)
                refinedTau += std::clamp((s0 - s2) / denom, -0.5f, 0.5f);

            const float freq = static_cast<float>(sr / static_cast<double>(refinedTau));
            if (freq >= 55.0f && freq <= 1250.0f)
            {
                const float exactMidi = 69.0f + 12.0f * std::log2(freq / 440.0f);
                const int nearestMidi = static_cast<int>(std::lround(exactMidi));
                result.frequencyHz = freq;
                result.midiNote = nearestMidi;
                result.cents = (exactMidi - static_cast<float>(nearestMidi)) * 100.0f;
                result.valid = true;
            }
        }

        lastReading = result;
        return result;
    }

private:
    std::atomic<double> sampleRate { 48000.0 };
    std::atomic<bool> active { true };
    std::atomic<bool> hasNewFrame { false };
    std::atomic<bool> readingFlag { false };

    std::array<float, kWindowSize> captureBuf{};
    std::array<float, kWindowSize> analysisBuf{};
    int writePos = 0;
    TunerReading lastReading{};
};

} // namespace openrig::dsp
