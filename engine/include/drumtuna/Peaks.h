#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace drumtuna
{

struct SpectralPeak
{
    double frequencyHz = 0.0;
    double levelDb = -300.0;
    double prominenceDb = 0.0;
};

// Parabola through three equally spaced dB levels. Returns the offset of its vertex from the middle
// point (between -0.5 and 0.5) and writes the vertex level.
inline double parabolicPeak(double left, double middle, double right, double& levelDb)
{
    const double denominator = left - 2.0 * middle + right;
    const double offset = denominator < 0.0 ? std::clamp(0.5 * (left - right) / denominator, -0.5, 0.5) : 0.0;
    levelDb = middle - 0.25 * (left - right) * offset;
    return offset;
}

// Local maxima of levelsDb between lowHz and highHz, refined by parabolic interpolation.
// Keeps peaks within rangeDb of the strongest one and with at least minProminenceDb of prominence:
// the drop to the deepest valley before reaching higher ground on either side.
inline void findPeaks(const std::vector<double>& levelsDb, std::size_t numBins, double binHz, double lowHz, double highHz,
                      double rangeDb, double minProminenceDb, std::vector<SpectralPeak>& peaks)
{
    peaks.clear();
    if (numBins < 4 || binHz <= 0.0)
        return;

    const auto first = std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(lowHz / binHz)));
    const auto last = std::min(numBins - 2, static_cast<std::size_t>(std::floor(highHz / binHz)));
    if (first >= last)
        return;

    double strongest = -300.0;
    for (auto k = first; k <= last; ++k)
        strongest = std::max(strongest, levelsDb[k]);

    for (auto k = first; k <= last; ++k)
    {
        const double here = levelsDb[k];
        if (here < strongest - rangeDb || here <= levelsDb[k - 1] || here < levelsDb[k + 1])
            continue;

        double leftValley = here;
        for (auto j = k; j-- > 0;)
        {
            if (levelsDb[j] > here)
                break;
            leftValley = std::min(leftValley, levelsDb[j]);
        }

        double rightValley = here;
        for (auto j = k + 1; j < numBins; ++j)
        {
            if (levelsDb[j] > here)
                break;
            rightValley = std::min(rightValley, levelsDb[j]);
        }

        const double prominence = here - std::max(leftValley, rightValley);
        if (prominence < minProminenceDb)
            continue;

        double levelDb = here;
        const double offset = parabolicPeak(levelsDb[k - 1], here, levelsDb[k + 1], levelDb);
        peaks.push_back({ (static_cast<double>(k) + offset) * binHz, levelDb, prominence });
    }
}

} // namespace drumtuna
