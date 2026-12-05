#pragma once

#include "synth/Synth.h"

#include <drumtuna/StrikeAnalyzer.h>

#include <algorithm>
#include <cstddef>
#include <vector>

namespace drumtuna::test
{

inline constexpr double strikeStartSec = 0.3;

// Silence, one strike at strikeStartSec, then silence until totalSec.
inline std::vector<float> singleStrike(double rateHz, const synth::Strike& strike, synth::Random& random, double totalSec = 1.6)
{
    std::vector<float> signal(static_cast<std::size_t>(totalSec * rateHz), 0.0f);
    synth::addStrike(signal, static_cast<std::size_t>(strikeStartSec * rateHz), rateHz, strike, random);
    return signal;
}

// Adds white noise at the given SNR, measured against the strike over its first 300 ms.
inline void addNoiseAtSnr(std::vector<float>& signal, double rateHz, double snrDb, synth::Random& random, bool pink = false)
{
    const double strikeRms = synth::rms(signal, static_cast<std::size_t>(strikeStartSec * rateHz),
                                        static_cast<std::size_t>(0.3 * rateHz));
    const double noiseRms = strikeRms / std::pow(10.0, snrDb / 20.0);
    if (pink)
        synth::addPinkNoise(signal, noiseRms, random);
    else
        synth::addWhiteNoise(signal, noiseRms, random);
}

// Adds a resonance answering the strike (see synth::resonance).
inline void addResonance(std::vector<float>& signal, double rateHz, double hz, double decaySec, double relativeDb)
{
    const auto answer = synth::resonance(signal, static_cast<std::size_t>(strikeStartSec * rateHz), rateHz, hz, decaySec, relativeDb);
    for (std::size_t i = 0; i < signal.size(); ++i)
        signal[i] += answer[i];
}

// Runs the analyzer over a whole signal in host-sized blocks.
inline std::vector<StrikeResult> analyze(const std::vector<float>& signal, double rateHz, const AnalysisConfig& config,
                                         std::size_t blockSize = 512)
{
    StrikeAnalyzer analyzer;
    analyzer.prepare(rateHz);
    analyzer.setConfig(config);
    std::vector<StrikeResult> results;
    for (std::size_t start = 0; start < signal.size(); start += blockSize)
    {
        const auto n = std::min(blockSize, signal.size() - start);
        analyzer.process(signal.data() + start, n, [&](const StrikeResult& result) { results.push_back(result); });
    }
    return results;
}

} // namespace drumtuna::test
