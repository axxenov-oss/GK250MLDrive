#include "GK250MLDSP.h"
#include <algorithm>
#include <cmath>

namespace gk250ml
{
namespace
{
constexpr double pi = 3.1415926535897932384626433832795;
constexpr float lf353SupplyLimit = 1.10f;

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
    const double x = static_cast<double>(input);
    const double y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return static_cast<float>(y);
}

void GK250MLDSP::prepare(double oversampledSampleRate) noexcept
{
    fs = std::max(oversampledSampleRate, 48000.0);
    inputHighPass.setHighPass(fs, 50.0, 0.7071067811865476);
    inputLowPass.setLowPass(fs, 30000.0, 0.7071067811865476);
    preDistortionNotch.setPeaking(fs, 200.0, -3.4, 0.78);
    leadPostLowPass.setLowPass(fs, 3000.0, 0.7071067811865476);
    dcBlocker.setHighPass(fs, 8.0, 0.7071067811865476);
    reset();
    setGain(gain);
}

void GK250MLDSP::reset() noexcept
{
    inputHighPass.reset();
    inputLowPass.reset();
    preDistortionNotch.reset();
    leadPostLowPass.reset();
    dcBlocker.reset();
}

void GK250MLDSP::setGain(float newGain) noexcept
{
    gain = std::clamp(newGain, 0.0f, 10.0f);
    const float g = gain / 10.0f;

    // One front-panel macro adjusts the three Channel-B gain trim points.
    // These are normalized drive mappings; R35/R36/R37 values are not copied
    // directly because exact pot tapers and loading require solving the full
    // board network and then checking it against a physical amplifier.
    drive1 = 1.0f + 3.3f * g;
    drive2 = 1.0f + 3.0f * g;
    drive3 = 1.0f + 2.6f * g;

    // Level-match the processed signal over the useful Lead range so Gain
    // primarily changes saturation/texture rather than raw loudness.
    outputCompensation = 1.0f / (1.0f + 0.65f * gain);
}

float GK250MLDSP::jfetCurrentMilliAmps(float vds, float vgsOff,
                                      float idssMilliAmps,
                                      float outputConductance) noexcept
{
    const float magnitude = std::abs(vds);
    const float pinchOff = std::max(vgsOff, 0.25f);
    const float normalizedVds = magnitude / pinchOff;

    // J406 output law with VGS tied to source:
    // ohmic region: ID/IDSS = 2u - u^2, u = VDS/|VP|;
    // saturation: ID approaches IDSS, with finite output conductance.
    float normalizedCurrent = 0.0f;
    if (normalizedVds < 1.0f)
        normalizedCurrent = 2.0f * normalizedVds - normalizedVds * normalizedVds;
    else
        normalizedCurrent = 1.0f + outputConductance * (magnitude - pinchOff);

    return std::max(0.0f, normalizedCurrent) * idssMilliAmps;
}

float GK250MLDSP::currentClipper(float input, float drive,
                                 const JfetPair& pair) noexcept
{
    const bool positiveHalf = input >= 0.0f;
    const float vds = std::abs(input) * drive;
    const float vgsOff = positiveHalf ? pair.vgsOffPositive : pair.vgsOffNegative;
    const float idss = positiveHalf ? pair.idssPositiveMilliAmps
                                    : pair.idssNegativeMilliAmps;
    const float currentMilliAmps = jfetCurrentMilliAmps(
        vds, vgsOff, idss, pair.outputConductance);

    // Effective transimpedance used to map the current-regulator law into the
    // surrounding op-amp feedback network. This normalized value is a model
    // coefficient, not a claimed factory resistor value.
    const float outputVolts = currentMilliAmps * pair.transimpedanceKOhms;
    return std::copysign(outputVolts, input);
}

float GK250MLDSP::lf353OutputLimit(float input) noexcept
{
    return std::clamp(input, -lf353SupplyLimit, lf353SupplyLimit);
}

float GK250MLDSP::processSample(float input) noexcept
{
    float x = inputHighPass.process(input);
    x = inputLowPass.process(x);
    x = preDistortionNotch.process(x);

    // Channel B / Lead signal path: three cascaded J406 current-regulator
    // clippers, with LF353-stage output limits between nonlinear sections.
    x = currentClipper(x, drive1, clipper1);
    x = lf353OutputLimit(x);

    x = currentClipper(x, drive2, clipper2);
    x = lf353OutputLimit(x);

    x = currentClipper(x, drive3, clipper3);
    x = lf353OutputLimit(x);

    x = leadPostLowPass.process(x);
    x = dcBlocker.process(x);
    return x * outputCompensation;
}
}
