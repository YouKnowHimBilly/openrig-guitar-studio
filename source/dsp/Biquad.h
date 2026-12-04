#pragma once

#include <algorithm>
#include <cmath>

namespace openrig::dsp {

constexpr double kPi = 3.14159265358979323846;

struct Biquad {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept
    {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    inline float process(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void setLowPass(double sr, double freq, double q = 0.7071) noexcept
    {
        freq = std::clamp(freq, 15.0, sr * 0.47);
        const double w0 = 2.0 * kPi * freq / sr;
        const double cosw = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * std::max(0.1, q));
        const double a0 = 1.0 + alpha;
        b0 = static_cast<float>(((1.0 - cosw) * 0.5) / a0);
        b1 = static_cast<float>((1.0 - cosw) / a0);
        b2 = b0;
        a1 = static_cast<float>((-2.0 * cosw) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    void setHighPass(double sr, double freq, double q = 0.7071) noexcept
    {
        freq = std::clamp(freq, 10.0, sr * 0.47);
        const double w0 = 2.0 * kPi * freq / sr;
        const double cosw = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * std::max(0.1, q));
        const double a0 = 1.0 + alpha;
        b0 = static_cast<float>(((1.0 + cosw) * 0.5) / a0);
        b1 = static_cast<float>(-(1.0 + cosw) / a0);
        b2 = b0;
        a1 = static_cast<float>((-2.0 * cosw) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    void setPeaking(double sr, double freq, double q, double gainDb) noexcept
    {
        freq = std::clamp(freq, 15.0, sr * 0.47);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freq / sr;
        const double cosw = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * std::max(0.1, q));
        const double a0 = 1.0 + alpha / A;
        b0 = static_cast<float>((1.0 + alpha * A) / a0);
        b1 = static_cast<float>((-2.0 * cosw) / a0);
        b2 = static_cast<float>((1.0 - alpha * A) / a0);
        a1 = static_cast<float>((-2.0 * cosw) / a0);
        a2 = static_cast<float>((1.0 - alpha / A) / a0);
    }

    void setLowShelf(double sr, double freq, double slope, double gainDb) noexcept
    {
        freq = std::clamp(freq, 15.0, sr * 0.47);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freq / sr;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = sinw * 0.5 * std::sqrt(std::max(0.01, (A + 1.0 / A) * (1.0 / std::max(0.1, slope) - 1.0) + 2.0));
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        const double a0 = (A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha;
        b0 = static_cast<float>((A * ((A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha)) / a0);
        b1 = static_cast<float>((2.0 * A * ((A - 1.0) - (A + 1.0) * cosw)) / a0);
        b2 = static_cast<float>((A * ((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha)) / a0);
        a1 = static_cast<float>((-2.0 * ((A - 1.0) + (A + 1.0) * cosw)) / a0);
        a2 = static_cast<float>(((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha) / a0);
    }

    void setHighShelf(double sr, double freq, double slope, double gainDb) noexcept
    {
        freq = std::clamp(freq, 15.0, sr * 0.47);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freq / sr;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = sinw * 0.5 * std::sqrt(std::max(0.01, (A + 1.0 / A) * (1.0 / std::max(0.1, slope) - 1.0) + 2.0));
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        const double a0 = (A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha;
        b0 = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha)) / a0);
        b1 = static_cast<float>((-2.0 * A * ((A - 1.0) + (A + 1.0) * cosw)) / a0);
        b2 = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha)) / a0);
        a1 = static_cast<float>((2.0 * ((A - 1.0) - (A + 1.0) * cosw)) / a0);
        a2 = static_cast<float>(((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha) / a0);
    }
};

struct DcBlocker {
    float x1 = 0.0f, y1 = 0.0f;
    float r = 0.995f;

    void prepare(double sr) noexcept
    {
        r = static_cast<float>(std::exp(-2.0 * kPi * 12.0 / std::max(1000.0, sr)));
        reset();
    }

    void reset() noexcept
    {
        x1 = 0.0f;
        y1 = 0.0f;
    }

    inline float process(float x) noexcept
    {
        const float y = x - x1 + r * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};

} // namespace openrig::dsp
