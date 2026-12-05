#pragma once

#include "Notes.h"
#include "Peaks.h"
#include "Spectrum.h"
#include "Types.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <vector>

namespace drumtuna
{

// Estimates the pitch of one strike from the samples that follow its onset.
//
// A drum head is not a harmonic instrument: its modes sit at about 1, 1.59, 2.14 and 2.30 times the
// fundamental. So instead of looking for a harmonic series we take a long zero-padded FFT after the
// attack, refine the peaks by parabolic interpolation and pick the mode we want by physical rules.
class PitchEstimator
{
public:
    static constexpr int maxZeroPad = 8;

    void prepare(double rateHz, double maxDurationSec)
    {
        rate = rateHz;
        spectrum.prepare(nextPowerOfTwo(secondsToSamples(maxDurationSec, rate) * maxZeroPad));
        peaks.reserve(256);
        frames.reserve(512);
    }

    // x[0] is the onset sample.
    StrikeResult estimate(const double* x, std::size_t n, const AnalysisConfig& config)
    {
        StrikeResult result;
        const auto skip = secondsToSamples(config.attackSkipSec, rate);
        if (n <= skip)
            return result;

        const auto length = std::min(n - skip, secondsToSamples(config.windowSec, rate));
        if (length < std::max<std::size_t>(16, secondsToSamples(config.minWindowSec, rate)))
            return result;

        const auto zeroPad = static_cast<std::size_t>(std::clamp(config.zeroPadFactor, 1, maxZeroPad));
        if (! spectrum.compute(x + skip, length, nextPowerOfTwo(length * zeroPad), config.window))
            return result;

        const bool lugs = config.target == AnalysisTarget::LugMode;
        const double low = lugs ? config.lugFMinHz : config.fMinHz;
        // Above the fundamental band too: its higher modes tell a real fundamental from a stray resonance.
        const double high = std::min(lugs ? config.lugFMaxHz : 3.0 * config.fMaxHz, 0.45 * rate);
        findPeaks(spectrum.levels(), spectrum.numBins(), rate / static_cast<double>(spectrum.fftSize()), low, high,
                  config.peakRangeDb, config.minProminenceDb, peaks);

        const SpectralPeak* chosen = lugs ? chooseLugMode(config) : chooseFundamental(config);
        if (chosen == nullptr)
            return result;

        const double chosenHz = chosen->frequencyHz;
        result.valid = true;
        result.frequencyHz = chosenHz;
        result.confidence = std::clamp((chosen->prominenceDb - config.minProminenceDb) / 24.0, 0.0, 1.0);
        reportPeaks(result);

        if (config.trackGlide)
        {
            if (const auto settled = trackSettledFrequency(x, n, skip, chosenHz))
            {
                result.frequencyHz = *settled;
                result.glideCorrected = true;
            }
        }
        return result;
    }

private:
    static constexpr double lowerModeRangeDb = 20.0;
    static constexpr double modeRatioTolerance = 0.06;
    static constexpr double familyMargin = 1.25; // a lower candidate must explain clearly more
    static constexpr std::array<double, 6> membraneRatios { 1.0, 1.593, 2.136, 2.295, 2.653, 2.917 };
    static constexpr double lugSearchCents = 120.0;
    static constexpr double trackSearchCents = 150.0;
    static constexpr double minGlideCents = 3.0;
    static constexpr double maxResidualCents = 4.0;

    struct Frame
    {
        double timeSec;
        double cents;
        double weight;
    };

    const SpectralPeak* chooseFundamental(const AnalysisConfig& config) const
    {
        const SpectralPeak* strongest = nullptr;
        for (const auto& peak : peaks)
            if (peak.frequencyHz >= config.fMinHz && peak.frequencyHz <= config.fMaxHz
                && (strongest == nullptr || peak.levelDb > strongest->levelDb))
                strongest = &peak;

        if (strongest == nullptr)
            return nullptr;

        // Struck off center, the (1,1) or (2,1) mode can be louder than the fundamental, which then sits
        // below the strongest peak at a membrane mode ratio. But so can a resonance of another drum or of
        // the room. A real fundamental brings its whole family of modes: the candidate that explains more
        // of the spectrum with membrane ratios wins.
        const SpectralPeak* fundamental = strongest;
        double bestScore = modeFamilyScore(strongest->frequencyHz);
        for (const auto& peak : peaks)
        {
            if (peak.frequencyHz < config.fMinHz || peak.frequencyHz >= strongest->frequencyHz
                || peak.levelDb < strongest->levelDb - lowerModeRangeDb)
                continue;

            if (! isHigherModeRatio(strongest->frequencyHz / peak.frequencyHz))
                continue;

            const double score = modeFamilyScore(peak.frequencyHz);
            if (score > familyMargin * bestScore)
            {
                fundamental = &peak;
                bestScore = score;
            }
        }
        return fundamental;
    }

    // True if ratio is close to the ratio of a higher membrane mode to the fundamental. The window is wider
    // than modeRatioTolerance: air loading and the second head move real modes around.
    static bool isHigherModeRatio(double ratio)
    {
        for (std::size_t i = 1; i < membraneRatios.size(); ++i)
            if (std::abs(ratio - membraneRatios[i]) <= 0.08 * membraneRatios[i])
                return true;
        return false;
    }

    // Amplitude of the spectral peaks that sit at membrane mode ratios of fundamentalHz.
    double modeFamilyScore(double fundamentalHz) const
    {
        double score = 0.0;
        for (const auto& peak : peaks)
        {
            const double ratio = peak.frequencyHz / fundamentalHz;
            for (const double modeRatio : membraneRatios)
            {
                if (std::abs(ratio - modeRatio) <= modeRatioTolerance * modeRatio)
                {
                    score += std::pow(10.0, peak.levelDb / 20.0);
                    break;
                }
            }
        }
        return score;
    }

    // Near a lug the dominant mode is measured. Once other lugs are known, the peak closest to them
    // is preferred, so every lug is compared on the same mode.
    const SpectralPeak* chooseLugMode(const AnalysisConfig& config) const
    {
        const SpectralPeak* best = nullptr;
        if (config.lugReferenceHz > 0.0)
            for (const auto& peak : peaks)
                if (std::abs(centsBetween(config.lugReferenceHz, peak.frequencyHz)) <= lugSearchCents
                    && (best == nullptr || peak.levelDb > best->levelDb))
                    best = &peak;

        if (best == nullptr)
            for (const auto& peak : peaks)
                if (best == nullptr || peak.levelDb > best->levelDb)
                    best = &peak;
        return best;
    }

    void reportPeaks(StrikeResult& result)
    {
        const auto count = std::min(peaks.size(), maxReportedPeaks);
        std::partial_sort(peaks.begin(), peaks.begin() + static_cast<std::ptrdiff_t>(count), peaks.end(),
                          [](const SpectralPeak& a, const SpectralPeak& b) { return a.levelDb > b.levelDb; });
        for (std::size_t i = 0; i < count; ++i)
            result.peaks[i] = { peaks[i].frequencyHz, peaks[i].levelDb };
        result.numPeaks = count;
    }

    // Follows the chosen mode over short frames. Right after a hard strike the head is stretched more
    // and the pitch is higher; it glides down as the sound dies away. If the frames show such a glide,
    // the settled pitch is the end point of a fitted exponential: f(t) = f_end + glide * exp(-t / tau).
    std::optional<double> trackSettledFrequency(const double* x, std::size_t n, std::size_t skip, double targetHz)
    {
        const auto frame = secondsToSamples(std::clamp(10.0 / targetHz, 0.05, 0.25), rate);
        const auto hop = std::max<std::size_t>(1, secondsToSamples(0.01, rate));
        if (frame < 16 || n < skip + frame + 5 * hop)
            return std::nullopt;

        const auto fftSize = nextPowerOfTwo(frame * static_cast<std::size_t>(maxZeroPad));
        const double binHz = rate / static_cast<double>(fftSize);
        const auto lowBin = std::max<std::size_t>(
            1, static_cast<std::size_t>(targetHz * std::exp2(-trackSearchCents / 1200.0) / binHz));
        const auto highBin = std::min(
            fftSize / 2 - 1, static_cast<std::size_t>(std::ceil(targetHz * std::exp2(trackSearchCents / 1200.0) / binHz)));
        if (lowBin + 2 >= highBin)
            return std::nullopt;

        frames.clear();
        double loudestDb = -300.0;
        for (auto start = skip; start + frame <= n; start += hop)
        {
            if (! spectrum.compute(x + start, frame, fftSize, WindowType::Hann))
                break;

            const auto& levels = spectrum.levels();
            auto best = lowBin;
            for (auto k = lowBin + 1; k <= highBin; ++k)
                if (levels[k] > levels[best])
                    best = k;
            if (best == lowBin || best == highBin)
                continue;

            double levelDb = levels[best];
            const double offset = parabolicPeak(levels[best - 1], levels[best], levels[best + 1], levelDb);
            loudestDb = std::max(loudestDb, levelDb);
            if (levelDb < loudestDb - 35.0)
                break;

            const double hz = (static_cast<double>(best) + offset) * binHz;
            const double timeSec = (static_cast<double>(start) + 0.5 * static_cast<double>(frame)) / rate;
            frames.push_back({ timeSec, centsBetween(targetHz, hz), std::pow(10.0, levelDb / 20.0) });
        }

        if (frames.size() < 6)
            return std::nullopt;

        double weightSum = 0.0;
        double centsSum = 0.0;
        for (const auto& f : frames)
        {
            weightSum += f.weight;
            centsSum += f.weight * f.cents;
        }
        const double meanCents = centsSum / weightSum;
        double constantError = 0.0;
        for (const auto& f : frames)
            constantError += f.weight * (f.cents - meanCents) * (f.cents - meanCents);

        // Coarse search of the time constant on a log grid, then golden-section refinement around the best.
        const double span = frames.back().timeSec - frames.front().timeSec;
        constexpr int gridSize = 24;
        constexpr double tauMin = 0.015;
        constexpr double tauMax = 0.6;
        auto tauAt = [&](int i) { return tauMin * std::pow(tauMax / tauMin, static_cast<double>(i) / (gridSize - 1)); };

        GlideFit best;
        int bestIndex = -1;
        for (int i = 0; i < gridSize && tauAt(i) <= span; ++i)
        {
            const auto fit = fitGlide(tauAt(i));
            if (fit.error < best.error)
            {
                best = fit;
                bestIndex = i;
            }
        }
        if (bestIndex < 0)
            return std::nullopt;

        double low = tauAt(std::max(0, bestIndex - 1));
        double high = std::min(span, tauAt(std::min(gridSize - 1, bestIndex + 1)));
        const double golden = 0.5 * (std::sqrt(5.0) - 1.0);
        for (int iteration = 0; iteration < 20 && high > low; ++iteration)
        {
            const double a = high - golden * (high - low);
            const double b = low + golden * (high - low);
            const auto fitA = fitGlide(a);
            const auto fitB = fitGlide(b);
            if (fitA.error < best.error)
                best = fitA;
            if (fitB.error < best.error)
                best = fitB;
            if (fitA.error < fitB.error)
                high = b;
            else
                low = a;
        }

        const bool glides = best.glide > minGlideCents && best.error < 0.5 * constantError
                            && std::sqrt(best.error / weightSum) < maxResidualCents;
        if (! glides)
            return std::nullopt;
        return targetHz * std::exp2(best.end / 1200.0);
    }

    struct GlideFit
    {
        double error = std::numeric_limits<double>::max();
        double end = 0.0;
        double glide = 0.0;
    };

    // Weighted least squares of cents = end + glide * exp(-(t - t0) / tau) for a fixed tau.
    GlideFit fitGlide(double tau) const
    {
        const double t0 = frames.front().timeSec;
        double sw = 0.0, se = 0.0, see = 0.0, sc = 0.0, sec = 0.0;
        for (const auto& f : frames)
        {
            const double e = std::exp(-(f.timeSec - t0) / tau);
            sw += f.weight;
            se += f.weight * e;
            see += f.weight * e * e;
            sc += f.weight * f.cents;
            sec += f.weight * e * f.cents;
        }

        GlideFit fit;
        const double determinant = sw * see - se * se;
        if (determinant <= 1.0e-12 * sw * see)
            return fit;

        fit.glide = (sw * sec - se * sc) / determinant;
        fit.end = (sc - fit.glide * se) / sw;
        fit.error = 0.0;
        for (const auto& f : frames)
        {
            const double residual = f.cents - (fit.end + fit.glide * std::exp(-(f.timeSec - t0) / tau));
            fit.error += f.weight * residual * residual;
        }
        return fit;
    }

    double rate = 8000.0;
    Spectrum spectrum;
    std::vector<SpectralPeak> peaks;
    std::vector<Frame> frames;
};

} // namespace drumtuna
