#pragma once

#include "Types.h"
#include "Window.h"

#include <pocketfft_hdronly.h>

#include <algorithm>
#include <complex>
#include <cstddef>
#include <vector>

namespace drumtuna
{

inline std::size_t nextPowerOfTwo(std::size_t n)
{
    std::size_t power = 1;
    while (power < n)
        power <<= 1;
    return power;
}

// Magnitude spectrum in dB of a windowed, zero-padded frame. Levels are scaled so that a full-scale
// sinusoid reads about 0 dB. Zero-padding interpolates the spectrum between bins; it does not
// separate peaks closer than the window allows.
class Spectrum
{
public:
    void prepare(std::size_t maxFftSize)
    {
        input.assign(maxFftSize, 0.0);
        output.assign(maxFftSize / 2 + 1, {});
        levelsDb.assign(maxFftSize / 2 + 1, -300.0);
    }

    // Removes the mean of x[0, n), applies the window and transforms with an FFT of fftSize points.
    bool compute(const double* x, std::size_t n, std::size_t fftSize, WindowType window)
    {
        if (n < 2 || n > fftSize || fftSize > input.size())
            return false;

        double mean = 0.0;
        for (std::size_t i = 0; i < n; ++i)
            mean += x[i];
        mean /= static_cast<double>(n);

        double windowSum = 0.0;
        for (std::size_t i = 0; i < n; ++i)
        {
            const double w = windowValue(window, i, n);
            input[i] = (x[i] - mean) * w;
            windowSum += w;
        }
        std::fill(input.begin() + static_cast<std::ptrdiff_t>(n), input.begin() + static_cast<std::ptrdiff_t>(fftSize), 0.0);

        size = fftSize;
        pocketfft::r2c<double>({ fftSize }, { sizeof(double) }, { sizeof(std::complex<double>) }, 0, pocketfft::FORWARD,
                               input.data(), output.data(), 1.0);

        const double scale = 2.0 / windowSum;
        for (std::size_t k = 0; k < numBins(); ++k)
            levelsDb[k] = toDecibels(std::abs(output[k]) * scale);
        return true;
    }

    std::size_t fftSize() const { return size; }
    std::size_t numBins() const { return size / 2 + 1; }
    const std::vector<double>& levels() const { return levelsDb; }

private:
    std::vector<double> input;
    std::vector<std::complex<double>> output;
    std::vector<double> levelsDb;
    std::size_t size = 0;
};

} // namespace drumtuna
