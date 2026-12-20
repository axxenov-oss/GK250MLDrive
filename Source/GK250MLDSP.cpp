#include "GK250MLDSP.h"
#include <algorithm>
#include <cmath>

namespace gk250ml
{
namespace
{
constexpr double pi = 3.1415926535897932384626433832795;

inline void normalise(double& b0, double& b1, double& b2,
                      double& a0, double& a1, double& a2) noexcept
{
    const double invA0 = 1.0 / a0;
    b0 *= invA0;
    b1 *= invA0;
    b2 *= invA0;
    a1 *= invA0;
    a2 *= invA0;
}
}

void Biquad::reset() noexcept
{
    z1 = z2 = 0.0;
}

void Biquad::setHighPass(double sampleRate, double frequency, double q) noexcept
{
    const double w0 = 2.0 * pi * frequency / sampleRate;
    const double c = std::cos(w0);
    const double s = std::sin(w0);
    const double alpha = s / (2.0 * q);
    double nb0 = (1.0 + c) * 0.5;
    double nb1 = -(1.0 + c);
    double nb2 = (1.0 + c) * 0.5;
    double a0 = 1.0 + alpha;
    double na1 = -2.0 * c;
    double na2 = 1.0 - alpha;
    normalise(nb0, nb1, nb2, a0, na1, na2);
    b0 = nb0; b1 = nb1; b2 = nb2; a1 = na1; a2 = na2;
    reset();
}

void Biquad::setLowPass(double sampleRate, double frequency, double q) noexcept
{
    const double w0 = 2.0 * pi * frequency / sampleRate;
    const double c = std::cos(w0);
    const double s = std::sin(w0);
    const double alpha = s / (2.0 * q);
    double nb0 = (1.0 - c) * 0.5;
    double nb1 = 1.0 - c;
    double nb2 = (1.0 - c) * 0.5;
    double a0 = 1.0 + alpha;
    double na1 = -2.0 * c;
    double na2 = 1.0 - alpha;
    normalise(nb0, nb1, nb2, a0, na1, na2);
    b0 = nb0; b1 = nb1; b2 = nb2; a1 = na1; a2 = na2;
    reset();
}

void Biquad::setPeaking(double sampleRate, double frequency, double gainDb, double q) noexcept
{
    const double a = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * pi * frequency / sampleRate;
    const double c = std::cos(w0);
    const double s = std::sin(w0);
    const double alpha = s / (2.0 * q);
    double nb0 = 1.0 + alpha * a;
    double nb1 = -2.0 * c;
    double nb2 = 1.0 - alpha * a;
    double a0 = 1.0 + alpha / a;
    double na1 = -2.0 * c;
    double na2 = 1.0 - alpha / a;
    normalise(nb0, nb1, nb2, a0, na1, na2);
    b0 = nb0; b1 = nb1; b2 = nb2; a1 = na1; a2 = na2;
    reset();
}

float Biquad::process(float input) noexcept
{
    // Transposed Direct Form II.
    const double x = static_cast<double>(input);
    const double y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return static_cast<float>(y);
}

void GK250MLDSP::prepare(double oversampledSampleRate) noexcept
{
    fs = std::max(oversampledSampleRate, 48000.0);

    // Published 250ML block diagram shows an input buffer with ~50 Hz and
    // ~30 kHz limits, plus a mid-cut pre-distortion voicing filter.
    inputHighPass.setHighPass(fs, 50.0, 0.7071067811865476);
    inputLowPass.setLowPass(fs, 30000.0, 0.7071067811865476);
    preEmphasis.setPeaking(fs, 200.0, -3.4, 0.78);

    // Lead-branch post-filter: second-order low-pass close to 3 kHz.
    leadPostLowPass.setLowPass(fs, 3000.0, 0.7071067811865476);

    // Small DC blocker after the asymmetric stage models and protects hosts
    // from accumulated DC without changing guitar-band tone.
    dcBlocker.setHighPass(fs, 8.0, 0.7071067811865476);
    reset();
}

void GK250MLDSP::reset() noexcept
{
    inputHighPass.reset();
    inputLowPass.reset();
    preEmphasis.reset();
    leadPostLowPass.reset();
    dcBlocker.reset();
}

float GK250MLDSP::currentLimiterPair(float x, float limit, float asymmetry) noexcept
{
    // Smooth current-limiter transfer curve. A small stage-specific imbalance
    // keeps the three cascaded sections from sounding like one generic clipper.
    // The pair is approximately symmetrical, as expected from matched FETs.
    const float positiveLimit = limit * (1.0f + asymmetry);
    const float negativeLimit = limit * (1.0f - asymmetry);
    if (x >= 0.0f)
        return positiveLimit * std::tanh(x / positiveLimit);
    return -negativeLimit * std::tanh((-x) / negativeLimit);
}

float GK250MLDSP::processSample(float input) noexcept
{
    float x = inputHighPass.process(input);
    x = inputLowPass.process(x);
    x = preEmphasis.process(x);

    // Fixed mid-voicing between the more open Crunch response and the fuller
    // three-stage Lead response. All three FET-like current-limiter stages
    // remain in circuit; their drive is deliberately lower than a full-Lead
    // calibration. These are tuning constants, not claimed factory values.
    x *= 1.35f;
    x = currentLimiterPair(x * 1.12f, 0.84f,  0.018f);
    x = currentLimiterPair(x * 1.22f, 0.83f, -0.012f);
    x = currentLimiterPair(x * 1.15f, 0.82f,  0.014f);

    x = leadPostLowPass.process(x);
    x = dcBlocker.process(x);
    return x;
}
}
