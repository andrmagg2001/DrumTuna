#include <doctest.h>

#include <drumtuna/Decimator.h>
#include <drumtuna/Peaks.h>
#include <drumtuna/Spectrum.h>

#include <cmath>
#include <numbers>
#include <vector>

using namespace drumtuna;

namespace
{

std::vector<SpectralPeak> peaksOf(const std::vector<double>& x, double rate, double lowHz, double highHz)
{
    Spectrum spectrum;
    spectrum.prepare(1 << 16);
    REQUIRE(spectrum.compute(x.data(), x.size(), nextPowerOfTwo(x.size() * 8), WindowType::Hann));
    std::vector<SpectralPeak> peaks;
    findPeaks(spectrum.levels(), spectrum.numBins(), rate / static_cast<double>(spectrum.fftSize()), lowHz, highHz,
              30.0, 6.0, peaks);
    return peaks;
}

std::vector<double> sines(double rate, double seconds, std::initializer_list<std::pair<double, double>> components)
{
    std::vector<double> x(static_cast<std::size_t>(seconds * rate));
    for (std::size_t i = 0; i < x.size(); ++i)
        for (const auto& [hz, amplitude] : components)
            x[i] += amplitude * std::sin(2.0 * std::numbers::pi * hz * static_cast<double>(i) / rate + 0.3);
    return x;
}

} // namespace

TEST_CASE("Parabolic interpolation finds a stationary sinusoid between bins")
{
    for (const double hz : { 45.3, 100.7, 233.3 })
    {
        const auto peaks = peaksOf(sines(8000.0, 0.35, { { hz, 0.5 } }), 8000.0, 30.0, 500.0);
        REQUIRE(peaks.size() == 1);
        CHECK(peaks[0].frequencyHz == doctest::Approx(hz).epsilon(0.02 / hz));
        CHECK(peaks[0].levelDb == doctest::Approx(20.0 * std::log10(0.5)).epsilon(0.02));
    }
}

TEST_CASE("Two membrane modes are resolved")
{
    const auto peaks = peaksOf(sines(8000.0, 0.35, { { 100.0, 0.5 }, { 159.3, 0.2 } }), 8000.0, 30.0, 500.0);
    REQUIRE(peaks.size() == 2);
    CHECK(peaks[0].frequencyHz == doctest::Approx(100.0).epsilon(0.001));
    CHECK(peaks[1].frequencyHz == doctest::Approx(159.3).epsilon(0.001));
}

TEST_CASE("Decimator keeps the pass band and rejects aliases")
{
    for (const double inputRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Decimator decimator;
        decimator.prepare(inputRate);
        CHECK(decimator.outputRate() >= 8000.0);
        CHECK(decimator.outputRate() < 11000.0);

        auto outputRms = [&](double hz) {
            decimator.reset();
            double sum = 0.0;
            int count = 0;
            const auto n = static_cast<std::size_t>(inputRate);
            for (std::size_t i = 0; i < n; ++i)
            {
                double y = 0.0;
                if (decimator.process(0.5 * std::sin(2.0 * std::numbers::pi * hz * static_cast<double>(i) / inputRate), y)
                    && i > n / 2)
                {
                    sum += y * y;
                    ++count;
                }
            }
            return std::sqrt(sum / count);
        };

        CHECK(outputRms(300.0) == doctest::Approx(0.5 / std::sqrt(2.0)).epsilon(0.01));
        CHECK(outputRms(2500.0) == doctest::Approx(0.5 / std::sqrt(2.0)).epsilon(0.01));
        CHECK(outputRms(decimator.outputRate() * 0.75) < 0.5 / std::sqrt(2.0) * std::pow(10.0, -55.0 / 20.0));
    }
}
