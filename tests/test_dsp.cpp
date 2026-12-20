#include "GK250MLDSP.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
constexpr int sampleRate = 192000;
constexpr int sampleCount = sampleRate;
constexpr double frequency = 120.0;
constexpr int firstMeasureSample = sampleRate / 5;
constexpr int harmonicCount = 10;

struct ToneMetrics
{
    double rms = 0.0;
    double thd = 0.0;
    float peak = 0.0f;
};

ToneMetrics measure(gk250ml::GK250MLDSP& dsp, float inputPeak)
{
    double sumSquares = 0.0;
    double fundamentalSin = 0.0;
    double fundamentalCos = 0.0;
    std::array<double, harmonicCount - 1> harmonicSin {};
    std::array<double, harmonicCount - 1> harmonicCos {};
    float peak = 0.0f;
    int measuredSamples = 0;

    for (int i = 0; i < sampleCount; ++i)
    {
        const double phase = 2.0 * 3.14159265358979323846
                           * frequency * static_cast<double>(i) / sampleRate;
        const float input = inputPeak * static_cast<float>(std::sin(phase));
        const float output = dsp.processSample(input);
        if (!std::isfinite(output))
            return { 0.0, 1.0, std::numeric_limits<float>::infinity() };

        peak = std::max(peak, std::abs(output));
        if (i < firstMeasureSample)
            continue;

        const double y = static_cast<double>(output);
        sumSquares += y * y;
        fundamentalSin += y * std::sin(phase);
        fundamentalCos += y * std::cos(phase);

        for (int harmonic = 2; harmonic <= harmonicCount; ++harmonic)
        {
            const size_t index = static_cast<size_t>(harmonic - 2);
            const double hPhase = phase * static_cast<double>(harmonic);
            harmonicSin[index] += y * std::sin(hPhase);
            harmonicCos[index] += y * std::cos(hPhase);
        }
        ++measuredSamples;
    }

    const double count = static_cast<double>(measuredSamples);
    const double rms = std::sqrt(sumSquares / count);
    const double fundamentalAmplitude = 2.0
        * std::hypot(fundamentalSin, fundamentalCos) / count;

    double harmonicAmplitudeSquared = 0.0;
    for (size_t i = 0; i < harmonicSin.size(); ++i)
    {
        const double amplitude = 2.0 * std::hypot(harmonicSin[i], harmonicCos[i]) / count;
        harmonicAmplitudeSquared += amplitude * amplitude;
    }

    const double thd = fundamentalAmplitude > 1.0e-9
        ? std::sqrt(harmonicAmplitudeSquared) / fundamentalAmplitude : 0.0;
    return { rms, thd, peak };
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
    lead.setGain(7.9f);
    const auto leadMetrics = measure(lead, 0.18f);

    std::cout << "GK250ML J406 Lead model test\n"
              << "  Gain 0: RMS=" << cleanMetrics.rms
              << " THD=" << cleanMetrics.thd
              << " peak=" << cleanMetrics.peak << "\n"
              << "  Gain 7.9: RMS=" << leadMetrics.rms
              << " THD=" << leadMetrics.thd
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
        std::cerr << "Lead mode did not produce the expected harmonic increase.\n";
        return 2;
    }

    const double inputRms = 0.18 / std::sqrt(2.0);
    if (leadMetrics.rms > inputRms * 1.35)
    {
        std::cerr << "Lead output is too loud compared with input level.\n";
        return 3;
    }

    return 0;
}
