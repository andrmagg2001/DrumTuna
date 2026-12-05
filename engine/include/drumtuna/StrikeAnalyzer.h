#pragma once

#include "Decimator.h"
#include "OnsetDetector.h"
#include "PitchEstimator.h"
#include "Types.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace drumtuna
{

// Streaming strike analysis: decimates the input, detects onsets, captures each strike and estimates
// its pitch. Single threaded; it only reuses buffers allocated in prepare().
class StrikeAnalyzer
{
public:
    static constexpr double maxCaptureSec = 1.0;

    void prepare(double sampleRateHz)
    {
        inputRate = sampleRateHz;
        decimator.prepare(sampleRateHz);
        rate = decimator.outputRate();
        onsets.prepare(rate);
        estimator.prepare(rate, maxCaptureSec);
        capture.assign(secondsToSamples(maxCaptureSec, rate), 0.0);
        peakHoldCoefficient = std::exp(-1.0 / (0.02 * inputRate));
        clipLookbackSamples = static_cast<std::int64_t>(secondsToSamples(0.02, inputRate));
        setConfig(config);
        reset();
    }

    void setConfig(const AnalysisConfig& newConfig)
    {
        config = newConfig;
        onsets.setConfig(config);
        captureLength = std::clamp<std::size_t>(secondsToSamples(config.attackSkipSec + config.windowSec, rate), 1,
                                                std::max<std::size_t>(1, capture.size()));
    }

    const AnalysisConfig& currentConfig() const { return config; }

    void reset()
    {
        decimator.reset();
        onsets.reset();
        capturing = false;
        captured = 0;
        inputIndex = 0;
        onsetIndex = 0;
        peakHold = 0.0;
        strikePeak = 0.0;
        clipRun = 0;
        previousMagnitude = 0.0;
        lastClipIndex = std::numeric_limits<std::int64_t>::min() / 2;
    }

    // Calls onStrike(const StrikeResult&) for every finished strike, valid or not.
    template <typename Callback>
    void process(const float* x, std::size_t n, Callback&& onStrike)
    {
        for (std::size_t i = 0; i < n; ++i, ++inputIndex)
        {
            const double sample = static_cast<double>(x[i]);
            const double magnitude = std::abs(sample);
            peakHold = std::max(magnitude, peakHold * peakHoldCoefficient);
            strikePeak = std::max(strikePeak, magnitude);
            // Clipping is a flat top: identical samples in a row at full scale. A waveform normalised to
            // 0 dBFS also comes close to full scale, but its samples keep changing around the peak.
            const bool flat = magnitude >= config.clipLevel && std::abs(magnitude - previousMagnitude) < 1.0e-12;
            clipRun = flat ? clipRun + 1 : 0;
            if (clipRun + 1 >= clipRunSamples)
                lastClipIndex = inputIndex;
            previousMagnitude = magnitude;

            double y = 0.0;
            if (! decimator.process(sample, y))
                continue;

            if (onsets.process(y))
            {
                if (capturing)
                    finish(onStrike);
                start();
            }

            if (capturing)
            {
                capture[captured++] = y;
                if (captured >= captureLength)
                    finish(onStrike);
            }
        }
    }

    bool isCapturing() const { return capturing; }
    double analysisRate() const { return rate; }
    double noiseFloorDb() const { return onsets.noiseFloorDb(); }
    double envelopeDb() const { return onsets.envelopeDb(); }
    double timeSec() const { return static_cast<double>(inputIndex) / inputRate; }
    double lastClipTimeSec() const { return static_cast<double>(lastClipIndex) / inputRate; }

private:
    void start()
    {
        capturing = true;
        captured = 0;
        onsetIndex = inputIndex;
        strikePeak = peakHold;
        onsets.holdFloor(static_cast<double>(captureLength) / rate + 0.2);
    }

    template <typename Callback>
    void finish(Callback& onStrike)
    {
        capturing = false;
        auto result = estimator.estimate(capture.data(), captured, config);
        result.onsetTimeSec = static_cast<double>(onsetIndex) / inputRate;
        result.levelDb = toDecibels(strikePeak);
        result.clipped = lastClipIndex >= onsetIndex - clipLookbackSamples;
        onStrike(static_cast<const StrikeResult&>(result));
    }

    AnalysisConfig config;
    Decimator decimator;
    OnsetDetector onsets;
    PitchEstimator estimator;

    double inputRate = 48000.0;
    double rate = 8000.0;
    std::vector<double> capture;
    std::size_t captureLength = 1;
    std::size_t captured = 0;
    bool capturing = false;

    std::int64_t inputIndex = 0;
    std::int64_t onsetIndex = 0;
    std::int64_t lastClipIndex = 0;
    std::int64_t clipLookbackSamples = 0;
    static constexpr int clipRunSamples = 3;
    int clipRun = 0;
    double previousMagnitude = 0.0;
    double peakHold = 0.0;
    double peakHoldCoefficient = 0.0;
    double strikePeak = 0.0;
};

} // namespace drumtuna
