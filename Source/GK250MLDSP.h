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
    Behavioural circuit model of the GK 250ML / 250RL Channel B Lead preamp.

    The three nonlinear stages model the J406 dual-N-channel JFET current
    regulators used as the Lead clippers. Each half-cycle uses one matched
    device. The transfer law is based on the JFET ohmic-region / pinch-off
    equations, not a generic tanh waveshaper.

    Nominal device values are representative values inside the published
    J406 datasheet ranges. Factory trim settings are not directly measurable
    from the service manual, so the single Gain control maps to three internal
    stage-drive trims and is calibrated against the service manual's stated
    waveform test points. It is therefore a circuit-derived model, not a
    transistor-by-transistor SPICE clone of a measured physical amplifier.
*/
class GK250MLDSP
{
public:
    void prepare(double oversampledSampleRate) noexcept;
    void reset() noexcept;

    // Macro control 0..10. Default Lead setting is 8.
    void setGain(float gain) noexcept;
    float getGain() const noexcept { return gain; }

    float processSample(float input) noexcept;

private:
    struct JfetPair
    {
        float vgsOffPositive = 1.68f; // |VGS(off)|, volts
        float vgsOffNegative = 1.72f;
        float idssPositiveMilliAmps = 2.58f;
        float idssNegativeMilliAmps = 2.42f;
        float transimpedanceKOhms = 0.33f;
        float outputConductance = 0.006f; // normalized channel-length modulation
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

    JfetPair clipper1 { 1.66f, 1.72f, 2.62f, 2.38f, 0.33f, 0.006f };
    JfetPair clipper2 { 1.69f, 1.73f, 2.55f, 2.45f, 0.33f, 0.006f };
    JfetPair clipper3 { 1.67f, 1.71f, 2.60f, 2.40f, 0.33f, 0.006f };

    float gain = 8.0f;
    float drive1 = 3.64f;
    float drive2 = 3.58f;
    float drive3 = 3.40f;
    float outputCompensation = 0.217f;
    double fs = 192000.0;
};
}
