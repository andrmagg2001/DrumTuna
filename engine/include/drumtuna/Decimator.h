#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

namespace drumtuna
{

// Low-pass FIR (Kaiser windowed sinc) followed by integer downsampling. Drum fundamentals and the
// modes we track sit well below 3 kHz, so analysing at about 8 kHz keeps FFT sizes small and makes
// the cost the same at every host sample rate.
class Decimator
{
public:
    void prepare(double inputRateHz, double targetRateHz = 8000.0)
    {
        factor = std::max(1, static_cast<int>(inputRateHz / targetRateHz));
        outputRateHz = inputRateHz / factor;
        designFilter();
        history.assign(2 * taps.size(), 0.0);
        reset();
    }

    void reset()
    {
        std::fill(history.begin(), history.end(), 0.0);
        position = 0;
        phase = 0;
    }

    // Feeds one input sample. Returns true when an output sample has been written to y.
    bool process(double x, double& y)
    {
        const auto length = taps.size();
        history[position] = x;
        history[position + length] = x;
        position = position + 1 == length ? 0 : position + 1;

        if (++phase < factor)
            return false;

        phase = 0;
        const double* window = history.data() + position; // oldest to newest
        double sum = 0.0;
        for (std::size_t i = 0; i < length; ++i)
            sum += taps[i] * window[i];
        y = sum;
        return true;
    }

    double outputRate() const { return outputRateHz; }
    int decimationFactor() const { return factor; }

private:
    static double besselI0(double x)
    {
        double sum = 1.0;
        double term = 1.0;
        for (int k = 1; k < 64; ++k)
        {
            term *= 0.5 * x / k;
            const double squared = term * term;
            sum += squared;
            if (squared < 1.0e-14 * sum)
                break;
        }
        return sum;
    }

    void designFilter()
    {
        if (factor == 1)
        {
            taps.assign(1, 1.0);
            return;
        }

        // Pass band up to 0.4, stop band from 0.5 of the output rate, 60 dB of attenuation.
        constexpr double attenuationDb = 60.0;
        const double beta = 0.1102 * (attenuationDb - 8.7);
        const double transition = 2.0 * std::numbers::pi * 0.1 / factor;
        auto length = static_cast<std::size_t>(std::ceil((attenuationDb - 8.0) / (2.285 * transition))) + 1;
        length |= 1;

        const double cutoff = 0.45 / factor; // cycles per input sample
        const double middle = static_cast<double>(length - 1) / 2.0;
        taps.resize(length);
        double sum = 0.0;
        for (std::size_t i = 0; i < length; ++i)
        {
            const double t = static_cast<double>(i) - middle;
            const double sinc = t == 0.0 ? 2.0 * cutoff : std::sin(2.0 * std::numbers::pi * cutoff * t) / (std::numbers::pi * t);
            const double r = t / middle;
            taps[i] = sinc * besselI0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / besselI0(beta);
            sum += taps[i];
        }
        for (auto& tap : taps)
            tap /= sum;
    }

    std::vector<double> taps;
    std::vector<double> history;
    std::size_t position = 0;
    int phase = 0;
    int factor = 1;
    double outputRateHz = 0.0;
};

} // namespace drumtuna
