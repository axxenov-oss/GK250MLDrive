#pragma once

#include <algorithm>
#include <cmath>

namespace gk250ml
{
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

/**
    Circuit-derived behavioural model of the GK 250ML Channel B Lead preamp.

    Topology follows the documented input buffer, pre-distortion filter,
    drive stage, three J406 dual-N JFET current-clipping sections, and Lead
    post-filter. J406 parameters are drawn from the published device ranges;
    the selected nominal device points and normalized op-amp feedback loading
    are starting values pending physical-unit calibration.

    This is not a full transistor-by-transistor SPICE solution. The service
    manual's three Channel-B calibration checkpoints inform the Gain macro.
*/
class GK250MLDSP
{
public:
    void prepare(double oversampledSampleRate) noexcept;
    void reset() noexcept;
    void setGain(float gain) noexcept;
    float getGain() const noexcept { return gain; }
    float processSample(float input) noexcept;

private:
    struct JfetPair
    {
        float vgsOffPositive = 1.70f;
        float vgsOffNegative = 1.72f;
        float idssPositiveMilliAmps = 2.58f;
        float idssNegativeMilliAmps = 2.42f;
        float transimpedanceKOhms = 0.33f;
        float outputConductance = 0.006f;
    };

    static float jfetCurrentMilliAmps(float vds, float vgsOff,
                                      float idssMilliAmps,
                                      float outputConductance) noexcept;
    static float currentClipper(float input, float drive,
                                const JfetPair& pair) noexcept;
    static float lf353OutputLimit(float input) noexcept;

    Biquad inputHighPass;
    Biquad inputLowPass;
    Biquad preDistortionNotch;
    Biquad leadPostLowPass;
    Biquad dcBlocker;

    JfetPair clipper1 { 1.66f, 1.70f, 2.62f, 2.38f, 0.33f, 0.006f };
    JfetPair clipper2 { 1.69f, 1.73f, 2.55f, 2.45f, 0.33f, 0.006f };
    JfetPair clipper3 { 1.67f, 1.71f, 2.60f, 2.40f, 0.33f, 0.006f };

    float gain = 7.9f;
    float drive1 = 3.607f;
    float drive2 = 3.370f;
    float drive3 = 3.054f;
    float outputCompensation = 0.1630f;
    double fs = 192000.0;
};
}
