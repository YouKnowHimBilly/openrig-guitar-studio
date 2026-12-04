#pragma once

#include <algorithm>
#include <cmath>

namespace openrig::dsp {

class NoiseGate {
public:
    void prepare(double sr) noexcept
    {
        sampleRate = std::max(1000.0, sr);
        envAttack = std::exp(-1.0f / static_cast<float>(sampleRate * 0.0015));
        envRelease = std::exp(-1.0f / static_cast<float>(sampleRate * 0.045));
        gainAttack = std::exp(-1.0f / static_cast<float>(sampleRate * 0.002));
        gainRelease = std::exp(-1.0f / static_cast<float>(sampleRate * 0.045));
        holdSamples = static_cast<int>(sampleRate * 0.020);
        reset();
    }

    void reset() noexcept
    {
        envelope = 0.0f;
        gain = 1.0f;
        holdCounter = 0;
        isOpen = true;
    }

    inline float processSample(float x, bool enabled, float thresholdDb) noexcept
    {
        if (!enabled)
        {
            gain = 1.0f;
            isOpen = true;
            return x;
        }

        const float absX = std::abs(x);
        const float coeff = (absX > envelope) ? envAttack : envRelease;
        envelope = coeff * envelope + (1.0f - coeff) * absX;

        const float openThresh = std::pow(10.0f, thresholdDb / 20.0f);
        const float closeThresh = std::pow(10.0f, (thresholdDb - 6.0f) / 20.0f);

        if (envelope >= openThresh)
        {
            isOpen = true;
            holdCounter = holdSamples;
        }
        else if (isOpen && envelope < closeThresh)
        {
            if (holdCounter > 0)
                --holdCounter;
            else
                isOpen = false;
        }

        const float targetGain = isOpen ? 1.0f : 0.0f;
        const float gCoeff = (targetGain > gain) ? gainAttack : gainRelease;
        gain = gCoeff * gain + (1.0f - gCoeff) * targetGain;
        return x * gain;
    }

    float getCurrentGain() const noexcept { return gain; }

private:
    double sampleRate = 48000.0;
    float envAttack = 0.9f;
    float envRelease = 0.999f;
    float gainAttack = 0.9f;
    float gainRelease = 0.999f;
    int holdSamples = 1600;
    float envelope = 0.0f;
    float gain = 1.0f;
    int holdCounter = 0;
    bool isOpen = true;
};

} // namespace openrig::dsp
