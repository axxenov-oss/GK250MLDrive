#pragma once

#include <cmath>
#include <cstdint>

namespace gk250ml
{
/**
    Standalone DSP core for the GK 250ML-inspired Lead/Crunch preamp.

    This is a behavioural emulation, not a component-by-component SPICE model.
    The signal path follows the published 250ML block description:
      input conditioning -> mid-shaped pre-filter -> three cascaded soft FET
      current-limiter stages -> approximately 3 kHz post low-pass.

    The fixed voicing is intentionally between a lower-gain Crunch and the
    more compressed Lead character. No cab/speaker simulation is included.
*/
class Biquad
{
public:
    void reset() noexcept;
    void setHighPass(double sampleRate, double frequency, double q = 0.7071067811865476) noexcept;
    void setLowPass(double sampleRate, double frequency, double q = 0.7071067811865476) noexcept;
    void setPeaking(double sampleRate, double frequency, double gainDb, double q) noexcept;
    float process(float input) noexcept;

private:
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;
};

class GK250MLDSP
{
public:
    void prepare(double oversampledSampleRate) noexcept;
    void reset() noexcept;
    float processSample(float input) noexcept;

private:
    static float currentLimiterPair(float x, float limit, float asymmetry) noexcept;

    Biquad inputHighPass;
    Biquad inputLowPass;
    Biquad preEmphasis;
    Biquad leadPostLowPass;
    Biquad dcBlocker;

    double fs = 192000.0;
};
}
