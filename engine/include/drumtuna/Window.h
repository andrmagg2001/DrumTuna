#pragma once

#include "Types.h"

#include <cmath>
#include <cstddef>
#include <numbers>

namespace drumtuna
{

// Value of a symmetric window of length n at sample i.
inline double windowValue(WindowType type, std::size_t i, std::size_t n)
{
    if (n < 2)
        return 1.0;

    const double x = static_cast<double>(i) / static_cast<double>(n - 1);
    const double phase = 2.0 * std::numbers::pi * x;
    switch (type)
    {
        case WindowType::Hann:
            return 0.5 - 0.5 * std::cos(phase);
        case WindowType::BlackmanHarris:
            return 0.35875 - 0.48829 * std::cos(phase) + 0.14128 * std::cos(2.0 * phase)
                   - 0.01168 * std::cos(3.0 * phase);
        case WindowType::Gaussian:
        {
            constexpr double sigma = 0.4; // relative to half the window length
            const double d = (x - 0.5) / (0.5 * sigma);
            return std::exp(-0.5 * d * d);
        }
    }
    return 1.0;
}

} // namespace drumtuna
