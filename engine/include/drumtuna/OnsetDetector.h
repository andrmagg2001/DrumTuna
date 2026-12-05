#pragma once

#include "Types.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace drumtuna
{

// Finds strike onsets in a mono stream. The envelope must sit well above the background noise
// floor and rise fast, which ignores slow swells and the decay of the previous strike.
class OnsetDetector
{
public:
    void prepare(double rateHz)
    {
        rate = rateHz;
        attackCoefficient = std::exp(-1.0 / (0.0005 * rate));
        releaseCoefficient = std::exp(-1.0 / (0.05 * rate));
        floorFallCoefficient = std::exp(-1.0 / (0.1 * rate));
        floorRisePerSample = 3.0 / rate;
        warmupSamples = secondsToSamples(0.05, rate);
        history.assign(secondsToSamples(0.01, rate) + 1, -300.0);
        reset();
    }

    void setConfig(const AnalysisConfig& config)
    {
        thresholdDb = config.onsetThresholdDb;
        riseDb = config.onsetRiseDb;
        minLevelDb = config.minLevelDb;
        refractorySamples = secondsToSamples(config.refractorySec, rate);
    }

    void reset()
    {
        envelope = 0.0;
        levelDb = -300.0;
        floorDb = -60.0;
        std::fill(history.begin(), history.end(), -300.0);
        historyIndex = 0;
        samplesSinceOnset = refractorySamples;
        samplesSinceReset = 0;
        holdSamples = 0;
    }

    // Keeps the noise floor still while a strike rings, so the strike does not raise it.
    void holdFloor(double seconds) { holdSamples = secondsToSamples(seconds, rate); }

    // Returns true when a strike starts at this sample.
    bool process(double x)
    {
        const double magnitude = std::abs(x);
        const double coefficient = magnitude > envelope ? attackCoefficient : releaseCoefficient;
        envelope = coefficient * envelope + (1.0 - coefficient) * magnitude;
        levelDb = toDecibels(envelope);

        const double earlierDb = history[historyIndex]; // about 10 ms ago
        history[historyIndex] = levelDb;
        historyIndex = historyIndex + 1 == history.size() ? 0 : historyIndex + 1;

        // Right after a reset there is no noise floor estimate yet: learn it before triggering.
        if (samplesSinceReset < warmupSamples)
        {
            ++samplesSinceReset;
            floorDb = levelDb;
            return false;
        }

        if (holdSamples > 0)
            --holdSamples;
        else if (levelDb < floorDb)
            floorDb += (levelDb - floorDb) * (1.0 - floorFallCoefficient);
        else
            floorDb += floorRisePerSample;

        if (samplesSinceOnset < refractorySamples)
        {
            ++samplesSinceOnset;
            return false;
        }

        if (levelDb > floorDb + thresholdDb && levelDb > minLevelDb && levelDb - earlierDb >= riseDb)
        {
            samplesSinceOnset = 0;
            return true;
        }
        return false;
    }

    double envelopeDb() const { return levelDb; }
    double noiseFloorDb() const { return floorDb; }

private:
    double rate = 8000.0;
    double attackCoefficient = 0.0;
    double releaseCoefficient = 0.0;
    double floorFallCoefficient = 0.0;
    double floorRisePerSample = 0.0;
    double thresholdDb = 18.0;
    double riseDb = 9.0;
    double minLevelDb = -70.0;
    std::size_t refractorySamples = 0;
    std::size_t warmupSamples = 0;

    double envelope = 0.0;
    double levelDb = -300.0;
    double floorDb = -60.0;
    std::vector<double> history;
    std::size_t historyIndex = 0;
    std::size_t samplesSinceOnset = 0;
    std::size_t samplesSinceReset = 0;
    std::size_t holdSamples = 0;
};

} // namespace drumtuna
