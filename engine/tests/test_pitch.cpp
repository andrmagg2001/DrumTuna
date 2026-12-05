#include "TestSignals.h"

#include <doctest.h>

#include <drumtuna/Presets.h>

#include <cstdio>

using namespace drumtuna;

namespace
{

DrumType drumFor(double hz)
{
    if (hz <= 110.0)
        return DrumType::Kick;
    if (hz <= 320.0)
        return DrumType::RackTom;
    return DrumType::Snare;
}

// Analyzes a single strike and returns the error in cents (or a large value when nothing valid came out).
double centsError(const std::vector<float>& signal, double rate, DrumType drum, double trueHz, StrikeResult* out = nullptr)
{
    const auto results = test::analyze(signal, rate, makeConfig(drum, AnalysisTarget::Fundamental, 18.0));
    if (results.size() != 1 || ! results[0].valid)
        return 1.0e9;
    if (out != nullptr)
        *out = results[0];
    return centsBetween(trueHz, results[0].frequencyHz);
}

} // namespace

TEST_CASE("Clean single-mode decays are measured within a cent")
{
    double worst = 0.0;
    for (const double rate : { 44100.0, 48000.0, 96000.0 })
        for (const double hz : { 45.0, 60.0, 80.0, 100.0, 150.0, 200.0, 300.0, 400.0 })
            for (const double decay : { 0.15, 0.4, 1.0 })
            {
                synth::Random random(10);
                synth::Strike strike;
                strike.f0Hz = hz;
                strike.modes = { { 1.0, 1.0, decay, 0.7 } };
                const double error = centsError(test::singleStrike(rate, strike, random), rate, drumFor(hz), hz);
                CHECK_MESSAGE(std::abs(error) < 1.0, "rate " << rate << " Hz " << hz << " decay " << decay << " error " << error);
                worst = std::max(worst, std::abs(error));
            }
    MESSAGE("worst clean error: " << worst << " cents");
}

TEST_CASE("Center strikes with several modes, attack noise and background noise")
{
    for (int seed = 0; seed < 20; ++seed)
    {
        synth::Random random(100 + static_cast<std::uint64_t>(seed));
        synth::Strike strike;
        strike.f0Hz = random.uniform(80.0, 300.0);
        strike.modes = synth::membraneModes(random, synth::centerStrike(random), random.uniform(0.2, 0.6), 0.05);
        strike.attackNoise = 0.4;
        auto signal = test::singleStrike(48000.0, strike, random);
        test::addNoiseAtSnr(signal, 48000.0, 20.0, random);
        const double error = centsError(signal, 48000.0, DrumType::RackTom, strike.f0Hz);
        CHECK_MESSAGE(std::abs(error) < 3.0, "seed " << seed << " f0 " << strike.f0Hz << " error " << error);
    }
}

TEST_CASE("Off-center strikes still report the fundamental, not the louder (1,1) mode")
{
    for (int seed = 0; seed < 20; ++seed)
    {
        synth::Random random(200 + static_cast<std::uint64_t>(seed));
        synth::Strike strike;
        strike.f0Hz = random.uniform(80.0, 200.0);
        strike.modes = synth::membraneModes(random, synth::offCenterStrike(random), random.uniform(0.2, 0.6), 0.05);
        auto signal = test::singleStrike(48000.0, strike, random);
        test::addNoiseAtSnr(signal, 48000.0, 30.0, random);
        const double error = centsError(signal, 48000.0, DrumType::RackTom, strike.f0Hz);
        CHECK_MESSAGE(std::abs(error) < 3.0, "seed " << seed << " f0 " << strike.f0Hz << " error " << error);
    }
}

TEST_CASE("Pitch glide after a hard strike is corrected to the settled pitch")
{
    for (const double glide : { 0.01, 0.02, 0.05 })
        for (const double glideDecay : { 0.05, 0.15 })
        {
            synth::Random random(300);
            synth::Strike strike;
            strike.f0Hz = 140.0;
            strike.modes = synth::membraneModes(random, synth::centerStrike(random), 0.5, 0.0);
            strike.glide = glide;
            strike.glideDecaySec = glideDecay;
            auto signal = test::singleStrike(48000.0, strike, random);
            test::addNoiseAtSnr(signal, 48000.0, 30.0, random);
            StrikeResult result;
            const double error = centsError(signal, 48000.0, DrumType::RackTom, strike.f0Hz, &result);
            CHECK_MESSAGE(std::abs(error) < 3.0, "glide " << glide << " tau " << glideDecay << " error " << error
                                                           << " corrected " << result.glideCorrected);
        }
}

// With a close mic the room sits far below the drum. synth_report also measures louder room modes.
TEST_CASE("A room mode does not capture the kick")
{
    for (const double kickHz : { 50.0, 62.0, 70.0, 90.0 })
    {
        synth::Random random(400);
        synth::Strike kick;
        kick.f0Hz = kickHz;
        kick.modes = synth::membraneModes(random, synth::centerStrike(random), 0.35, 0.0);
        auto signal = test::singleStrike(48000.0, kick, random);

        // A 3 x 3 m room: first axial mode at 343 / (2 * 3) = 57 Hz, RT60 of about 1.5 s.
        test::addResonance(signal, 48000.0, 57.2, 0.22, -12.0);

        const double error = centsError(signal, 48000.0, DrumType::Kick, kickHz);
        CHECK_MESSAGE(std::abs(error) < 5.0, "kick " << kickHz << " error " << error);
    }
}

TEST_CASE("A sympathetic resonance of another drum does not capture the tom")
{
    for (int seed = 0; seed < 20; ++seed)
    {
        synth::Random random(500 + static_cast<std::uint64_t>(seed));
        synth::Strike tom;
        tom.f0Hz = random.uniform(85.0, 120.0);
        tom.modes = synth::membraneModes(random, synth::centerStrike(random), random.uniform(0.25, 0.5), 0.05);
        auto signal = test::singleStrike(48000.0, tom, random);

        // The kick answers the floor tom from below, at a ratio that looks like a membrane mode.
        test::addResonance(signal, 48000.0, tom.f0Hz / random.uniform(1.45, 1.75), 0.4, -14.0);
        test::addNoiseAtSnr(signal, 48000.0, 30.0, random);

        const double error = centsError(signal, 48000.0, DrumType::FloorTom, tom.f0Hz);
        CHECK_MESSAGE(std::abs(error) < 3.0, "seed " << seed << " tom " << tom.f0Hz << " error " << error);
    }
}
