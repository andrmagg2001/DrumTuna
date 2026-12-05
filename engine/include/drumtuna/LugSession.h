#pragma once

#include "Notes.h"
#include "StrikeAverager.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace drumtuna
{

inline constexpr int maxLugs = 16;

struct LugState
{
    bool measured = false;
    double hz = 0.0;
    double centsFromMean = 0.0;
    int strikes = 0;
    double spreadCents = 0.0;
};

// Measurements around one head, lug by lug. Every visit to a lug starts a fresh average, so the
// reading after turning a key reflects the new tension. After enough strikes it moves to the next lug.
class LugSession
{
public:
    void configure(int lugs, int strikesPerLug)
    {
        lugCount = std::clamp(lugs, 3, maxLugs);
        perLug = std::clamp(strikesPerLug, 1, StrikeAverager::maxStrikes);
        for (auto& averager : averagers)
            averager.setLength(perLug);
        if (current >= lugCount)
            current = 0;
        update();
    }

    void reset()
    {
        for (auto& averager : averagers)
            averager.reset();
        freshVisit.fill(false);
        current = 0;
        update();
    }

    void select(int lug)
    {
        if (lug < 0 || lug >= lugCount)
            return;
        current = lug;
        freshVisit[slot(current)] = true;
    }

    // Adds a strike measured at the current lug.
    void add(double hz)
    {
        auto& averager = averagers[slot(current)];
        if (freshVisit[slot(current)])
        {
            averager.reset();
            freshVisit[slot(current)] = false;
        }

        if (averager.add(hz) && averager.count() >= perLug)
            select((current + 1) % lugCount);
        update();
    }

    int lugs() const { return lugCount; }
    int strikesPerLug() const { return perLug; }
    int currentLug() const { return current; }
    const std::array<LugState, maxLugs>& states() const { return lugStates; }

    // Geometric mean of the measured lugs, 0 before the first one.
    double meanHz() const { return mean; }

    // Distance in cents between the highest and the lowest lug.
    double spreadCents() const { return spread; }

private:
    static std::size_t slot(int lug) { return static_cast<std::size_t>(lug); }

    void update()
    {
        double logSum = 0.0;
        int measured = 0;
        for (int lug = 0; lug < maxLugs; ++lug)
        {
            auto& state = lugStates[slot(lug)];
            const auto& averager = averagers[slot(lug)];
            state = {};
            if (lug >= lugCount || averager.count() == 0)
                continue;

            state.measured = true;
            state.strikes = averager.count();
            state.hz = averager.averageHz();
            state.spreadCents = averager.spreadCents();
            logSum += std::log2(state.hz);
            ++measured;
        }

        mean = measured > 0 ? std::exp2(logSum / measured) : 0.0;
        double lowest = 0.0;
        double highest = 0.0;
        for (int lug = 0; lug < lugCount; ++lug)
        {
            auto& state = lugStates[slot(lug)];
            if (! state.measured)
                continue;
            state.centsFromMean = centsBetween(mean, state.hz);
            lowest = std::min(lowest, state.centsFromMean);
            highest = std::max(highest, state.centsFromMean);
        }
        spread = measured > 1 ? highest - lowest : 0.0;
    }

    std::array<StrikeAverager, maxLugs> averagers {};
    std::array<bool, maxLugs> freshVisit {};
    std::array<LugState, maxLugs> lugStates {};
    int lugCount = 6;
    int perLug = 2;
    int current = 0;
    double mean = 0.0;
    double spread = 0.0;
};

} // namespace drumtuna
