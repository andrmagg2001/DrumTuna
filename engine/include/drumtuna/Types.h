#pragma once

#include <array>
#include <cmath>
#include <cstddef>

namespace drumtuna
{

enum class WindowType
{
    Hann,
    BlackmanHarris,
    Gaussian
};

enum class AnalysisTarget
{
    Fundamental, // lowest strong mode, struck near the center
    LugMode      // dominant mode, struck near a lug
};

// Settings for strike analysis. Times are in seconds and frequencies in Hz, never in samples,
// so the same settings work at every sample rate.
struct AnalysisConfig
{
    AnalysisTarget target = AnalysisTarget::Fundamental;
    double fMinHz = 70.0;
    double fMaxHz = 350.0;
    double lugFMinHz = 100.0;
    double lugFMaxHz = 800.0;
    double lugReferenceHz = 0.0; // 0 until a lug has been measured
    double attackSkipSec = 0.015;
    double windowSec = 0.35;
    double minWindowSec = 0.08;
    int zeroPadFactor = 8;
    WindowType window = WindowType::Hann;
    double peakRangeDb = 30.0;
    double minProminenceDb = 6.0;
    double onsetThresholdDb = 18.0;
    double onsetRiseDb = 9.0;
    double refractorySec = 0.12;
    double minLevelDb = -70.0;
    double clipLevel = 0.999;
    bool trackGlide = true;
};

struct Peak
{
    double frequencyHz = 0.0;
    double levelDb = -300.0;
};

inline constexpr std::size_t maxReportedPeaks = 8;

struct StrikeResult
{
    bool valid = false;
    double onsetTimeSec = 0.0;
    double frequencyHz = 0.0; // fundamental, or the lug mode when the target is LugMode
    double confidence = 0.0;  // 0 to 1
    double levelDb = -300.0;  // strike peak in dBFS
    bool clipped = false;
    bool glideCorrected = false;
    std::array<Peak, maxReportedPeaks> peaks {};
    std::size_t numPeaks = 0;
};

inline std::size_t secondsToSamples(double seconds, double rateHz)
{
    return seconds > 0.0 ? static_cast<std::size_t>(std::lround(seconds * rateHz)) : 0;
}

inline double toDecibels(double gain)
{
    return 20.0 * std::log10(gain + 1.0e-15);
}

} // namespace drumtuna
