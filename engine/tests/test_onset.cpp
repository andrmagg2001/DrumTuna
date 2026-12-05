#include "TestSignals.h"

#include <doctest.h>

#include <drumtuna/Presets.h>

using namespace drumtuna;

TEST_CASE("One strike in silence gives one onset at the right time")
{
    for (const double rate : { 44100.0, 48000.0, 96000.0 })
    {
        synth::Random random(1);
        synth::Strike strike;
        strike.f0Hz = 150.0;
        const auto results = test::analyze(test::singleStrike(rate, strike, random), rate,
                                           makeConfig(DrumType::RackTom, AnalysisTarget::Fundamental, 18.0));
        REQUIRE(results.size() == 1);
        CHECK(results[0].onsetTimeSec == doctest::Approx(test::strikeStartSec).epsilon(0.004 / test::strikeStartSec));
    }
}

TEST_CASE("Background noise alone triggers nothing")
{
    synth::Random random(2);
    std::vector<float> noise(static_cast<std::size_t>(20.0 * 48000.0), 0.0f);
    synth::addPinkNoise(noise, 0.01, random);
    const auto results = test::analyze(noise, 48000.0, makeConfig(DrumType::RackTom, AnalysisTarget::Fundamental, 18.0));
    CHECK(results.empty());
}

TEST_CASE("Strikes in quick succession are all detected")
{
    const double rate = 48000.0;
    synth::Random random(3);
    std::vector<float> signal(static_cast<std::size_t>(3.0 * rate), 0.0f);
    synth::Strike strike;
    strike.f0Hz = 180.0;
    for (const double at : { 0.2, 0.75, 1.3, 1.85 })
        synth::addStrike(signal, static_cast<std::size_t>(at * rate), rate, strike, random);

    const auto results = test::analyze(signal, rate, makeConfig(DrumType::RackTom, AnalysisTarget::Fundamental, 18.0));
    REQUIRE(results.size() == 4);
    for (const auto& result : results)
    {
        CHECK(result.valid);
        CHECK(std::abs(centsBetween(180.0, result.frequencyHz)) < 2.0);
    }
}

TEST_CASE("Clipped strikes are flagged")
{
    const double rate = 48000.0;
    synth::Random random(4);
    synth::Strike strike;
    strike.f0Hz = 120.0;
    strike.gain = 0.9;
    auto signal = test::singleStrike(rate, strike, random);
    synth::hardClip(signal, 4.0);
    const auto results = test::analyze(signal, rate, makeConfig(DrumType::RackTom, AnalysisTarget::Fundamental, 18.0));
    REQUIRE(results.size() == 1);
    CHECK(results[0].clipped);
}

TEST_CASE("A single full-scale peak is not clipping")
{
    // A track normalised to 0 dBFS touches full scale on one sample; that is not a clipped strike.
    const double rate = 48000.0;
    synth::Random random(6);
    synth::Strike strike;
    strike.f0Hz = 120.0;
    auto signal = test::singleStrike(rate, strike, random);
    float peak = 0.0f;
    for (const float s : signal)
        peak = std::max(peak, std::abs(s));
    for (auto& s : signal)
        s /= peak;
    const auto results = test::analyze(signal, rate, makeConfig(DrumType::RackTom, AnalysisTarget::Fundamental, 18.0));
    REQUIRE(results.size() == 1);
    CHECK_FALSE(results[0].clipped);
}
