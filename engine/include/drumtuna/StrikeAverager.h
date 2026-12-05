#pragma once

#include "Notes.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace drumtuna
{

// Robust average of consecutive strikes, computed in cents (a log scale) rather than in Hz.
// Outliers are rejected. A clear jump repeated on two strikes means the drum was retuned, and
// starts a new average.
class StrikeAverager
{
public:
    static constexpr int maxStrikes = 16;

    void setLength(int strikes) { length = std::clamp(strikes, 1, maxStrikes); }
    int capacity() const { return length; }

    void reset()
    {
        stored = 0;
        next = 0;
        pendingJump = false;
    }

    // Returns false when the strike was not used.
    bool add(double hz)
    {
        if (! isValidFrequency(hz))
            return false;

        const double pitch = 1200.0 * std::log2(hz);
        if (count() == 0)
        {
            push(pitch);
            return true;
        }

        const double distance = std::abs(pitch - median());
        if (distance > jumpCents)
        {
            if (pendingJump && std::abs(pitch - pendingPitch) <= 0.5 * jumpCents)
            {
                const double first = pendingPitch;
                reset();
                push(first);
                push(pitch);
                return true;
            }
            pendingJump = true;
            pendingPitch = pitch;
            return false;
        }

        pendingJump = false;
        if (count() >= 3 && distance > outlierLimitCents())
            return false;

        push(pitch);
        return true;
    }

    int count() const { return std::min(stored, length); }

    double averageHz() const
    {
        const int n = count();
        if (n == 0)
            return 0.0;

        double sum = 0.0;
        for (int i = 0; i < n; ++i)
            sum += recent(i);
        return std::exp2(sum / n / 1200.0);
    }

    // The frequencies in the current average, oldest first. Returns how many were written.
    int strikesHz(std::array<double, maxStrikes>& out) const
    {
        const int n = count();
        for (int i = 0; i < n; ++i)
            out[static_cast<std::size_t>(i)] = std::exp2(recent(n - 1 - i) / 1200.0);
        return n;
    }

    double spreadCents() const
    {
        const int n = count();
        if (n < 2)
            return 0.0;

        double sum = 0.0;
        for (int i = 0; i < n; ++i)
            sum += recent(i);
        const double mean = sum / n;
        double squares = 0.0;
        for (int i = 0; i < n; ++i)
            squares += (recent(i) - mean) * (recent(i) - mean);
        return std::sqrt(squares / (n - 1));
    }

private:
    static constexpr double jumpCents = 50.0;

    // The i-th most recent value; i = 0 is the newest.
    double recent(int i) const { return values[static_cast<std::size_t>((next - 1 - i + maxStrikes) % maxStrikes)]; }

    void push(double pitch)
    {
        values[static_cast<std::size_t>(next)] = pitch;
        next = (next + 1) % maxStrikes;
        stored = std::min(stored + 1, maxStrikes);
    }

    double medianOf(std::array<double, maxStrikes>& sorted, int n) const
    {
        const auto size = static_cast<std::size_t>(n);
        std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(size));
        return size % 2 == 1 ? sorted[size / 2] : 0.5 * (sorted[size / 2 - 1] + sorted[size / 2]);
    }

    double median() const
    {
        std::array<double, maxStrikes> sorted {};
        const int n = count();
        for (int i = 0; i < n; ++i)
            sorted[static_cast<std::size_t>(i)] = recent(i);
        return medianOf(sorted, n);
    }

    // Three robust standard deviations (from the median absolute deviation), kept between 12 and 30 cents.
    double outlierLimitCents() const
    {
        const double centre = median();
        std::array<double, maxStrikes> deviations {};
        const int n = count();
        for (int i = 0; i < n; ++i)
            deviations[static_cast<std::size_t>(i)] = std::abs(recent(i) - centre);
        return std::clamp(3.0 * 1.4826 * medianOf(deviations, n), 12.0, 30.0);
    }

    std::array<double, maxStrikes> values {};
    int stored = 0;
    int next = 0;
    int length = 5;
    bool pendingJump = false;
    double pendingPitch = 0.0;
};

} // namespace drumtuna
