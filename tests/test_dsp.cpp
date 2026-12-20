#include "GK250MLDSP.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
struct ToneMetrics
{
    double rms = 0.0;
    double thd = 0.0;
    float peak = 0.0f;
};

ToneMetrics measure(gk250ml::GK250MLDSP& dsp, float inputPeak)
{
    constexpr int sampleRate = 192000;
    constexpr int sampleCount = sampleRate;
    constexpr double frequency = 120.0; // integer number of cycles in one second
    constexpr int firstMeasureSample = sampleRate / 5;

    double sumSquares = 0.0;
    double fundamentalSin = 0.0;
    double fundamentalCos = 0.0;
    double harmonicPower = 0.0;
    float peak = 0.0f;
    int measuredSamples = 0;

    for (int i = 0; i < sampleCount; ++i)
    {
        const float input = inputPeak * static_cast<float>(std::sin(
            2.0 * 3.14159265358979323846 * frequency * static_cast<double>(i) / sampleRate));
        const float output = dsp.processSample(input);
        if (!std::isfinite(output))
            return { 0.0, 1.0, std::numeric_limits<float>::infinity() };

        peak = std::max(peak, std::abs(output));
        if (i < firstMeasureSample)
            continue;

        const double phase = 2.0 * 3.14159265358979323846
                           * frequency * static_cast<double>(i) / sampleRate;
        sumSquares += static_cast<double>(output) * output;
        fundamentalSin += static_cast<double>(output) * std::sin(phase);
        fundamentalCos += static_cast<double>(output) * std::cos(phase);

        for (int harmonic = 2; harmonic <= 10; ++harmonic)
        {
            const double hPhase = phase * static_cast<double>(harmonic);
            const double s = 2.0 * static_cast<double>(output) * std::sin(hPhase);
            const double c = 2.0 * static_cast<double>(output) * std::cos(hPhase);
            harmonicPower += (s * s + c * c) * 0.25;
        }
        ++measuredSamples;
    }

    const double rms = std::sqrt(sumSquares / static_cast<double>(measuredSamples));
    const double fundamentalAmplitude = 2.0
        * std::sqrt(fundamentalSin * fundamentalSin + fundamentalCos * fundamentalCos)
        / static_cast<double>(measuredSamples);
    const double harmonicRms = std::sqrt(harmonicPower)
        / static_cast<double>(measuredSamples);
    return { rms, fundamentalAmplitude > 1.0e-9 ? harmonicRms / fundamentalAmplitude : 0.0, peak };
}
}

int main()
{
    gk250ml::GK250MLDSP clean;
    clean.prepare(192000.0);
    clean.setGain(0.0f);
    const auto cleanMetrics = measure(clean, 0.18f);

    gk250ml::GK250MLDSP lead;
    lead.prepare(192000.0);
    lead.setGain(8.0f);
    const auto leadMetrics = measure(lead, 0.18f);

    std::cout << "GK250ML JFET current-clipper test\n"
              << "  Gain 0: RMS=" << cleanMetrics.rms
              << " THD proxy=" << cleanMetrics.thd
              << " peak=" << cleanMetrics.peak << "\n"
              << "  Gain 8: RMS=" << leadMetrics.rms
              << " THD proxy=" << leadMetrics.thd
              << " peak=" << leadMetrics.peak << "\n";

    if (!std::isfinite(cleanMetrics.rms) || !std::isfinite(leadMetrics.rms)
        || cleanMetrics.peak >= 1.0f || leadMetrics.peak >= 1.0f
        || cleanMetrics.rms <= 0.02 || leadMetrics.rms <= 0.02)
    {
        std::cerr << "DSP stability or output-level check failed.\n";
        return 1;
    }

    if (leadMetrics.thd < 0.12 || leadMetrics.thd < cleanMetrics.thd * 4.0)
    {
        std::cerr << "Lead mode did not produce enough nonlinear harmonics.\n";
        return 2;
    }

    return 0;
}
