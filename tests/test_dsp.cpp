#include <algorithm>
#include "GK250MLDSP.h"
#include <cmath>
#include <iostream>
#include <limits>

int main()
{
    gk250ml::GK250MLDSP dsp;
    dsp.prepare(192000.0);

    constexpr int sampleCount = 192000;
    constexpr double sampleRate = 192000.0;
    constexpr double frequency = 110.0;
    double sumSquares = 0.0;
    float peak = 0.0f;

    for (int i = 0; i < sampleCount; ++i)
    {
        const float input = 0.45f * static_cast<float>(std::sin(
            2.0 * 3.14159265358979323846 * frequency * static_cast<double>(i) / sampleRate));
        const float output = dsp.processSample(input);
        if (!std::isfinite(output))
        {
            std::cerr << "Non-finite DSP output at sample " << i << '\n';
            return 1;
        }
        peak = std::max(peak, std::abs(output));
        if (i > sampleCount / 4)
            sumSquares += static_cast<double>(output) * output;
    }

    const double rms = std::sqrt(sumSquares / (sampleCount * 0.75));
    std::cout << "GK250ML DSP smoke test\n"
              << "  peak: " << peak << "\n"
              << "  rms:  " << rms << "\n";

    if (peak <= 0.001f || peak >= 1.0f || rms <= 0.001)
    {
        std::cerr << "Unexpected output level.\n";
        return 2;
    }
    return 0;
}
