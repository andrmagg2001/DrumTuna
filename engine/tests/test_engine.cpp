#include "synth/Synth.h"

#include <doctest.h>

#include <drumtuna/Engine.h>

#include <vector>

using namespace drumtuna;

namespace
{

void run(Engine& engine, const std::vector<float>& signal, std::size_t blockSize = 256)
{
    for (std::size_t start = 0; start < signal.size(); start += blockSize)
        engine.process(signal.data() + start, std::min(blockSize, signal.size() - start));
}

} // namespace

TEST_CASE("Engine averages consecutive center strikes into the kit slot")
{
    for (const double rate : { 44100.0, 48000.0, 96000.0 })
    {
        synth::Random random(20);
        std::vector<float> signal(static_cast<std::size_t>(3.5 * rate), 0.0f);
        for (int i = 0; i < 4; ++i)
        {
            synth::Strike strike;
            strike.f0Hz = 150.0 * std::exp2(2.0 * random.gaussian() / 1200.0);
            strike.modes = synth::membraneModes(random, synth::centerStrike(random), 0.4, 0.03);
            strike.attackNoise = 0.5;
            synth::addStrike(signal, static_cast<std::size_t>((0.3 + 0.7 * i) * rate), rate, strike, random);
        }

        Engine engine;
        engine.prepare(rate);
        run(engine, signal);
        const auto& state = engine.snapshot();
        CHECK(state.strikeCount == 4);
        CHECK(state.averageCount == 4);
        CHECK(std::abs(centsBetween(150.0, state.averageHz)) < 3.0);
        CHECK(state.kit[static_cast<std::size_t>(KitSlot::Tom1)].measured);
        CHECK(state.lastStrike.valid);
    }
}

TEST_CASE("A pause between strikes starts a new average")
{
    const double rate = 48000.0;
    synth::Random random(21);
    std::vector<float> signal(static_cast<std::size_t>(6.0 * rate), 0.0f);
    synth::Strike strike;
    strike.f0Hz = 150.0;
    synth::addStrike(signal, static_cast<std::size_t>(0.3 * rate), rate, strike, random);
    synth::addStrike(signal, static_cast<std::size_t>(1.0 * rate), rate, strike, random);
    strike.f0Hz = 155.0;
    synth::addStrike(signal, static_cast<std::size_t>(4.5 * rate), rate, strike, random);

    Engine engine;
    engine.prepare(rate);
    run(engine, signal);
    CHECK(engine.snapshot().averageCount == 1);
    CHECK(std::abs(centsBetween(155.0, engine.snapshot().averageHz)) < 1.0);
}

TEST_CASE("Lug mode finds the detuned lug")
{
    const double rate = 48000.0;
    const std::array<double, 6> offsets { 0.0, 0.0, -15.0, 0.0, 3.0, 0.0 };
    synth::Random random(22);
    std::vector<float> signal(static_cast<std::size_t>(9.0 * rate), 0.0f);
    double at = 0.3;
    for (const double offset : offsets)
        for (int strikeIndex = 0; strikeIndex < 2; ++strikeIndex, at += 0.6)
        {
            synth::Strike strike;
            strike.f0Hz = 120.0 * std::exp2((offset + 0.5 * random.gaussian()) / 1200.0);
            strike.modes = synth::membraneModes(random, synth::lugStrike(random), 0.4, 0.0);
            synth::addStrike(signal, static_cast<std::size_t>(at * rate), rate, strike, random);
        }

    EngineSettings settings;
    settings.mode = Mode::Lugs;
    settings.lugCount = 6;
    settings.strikesPerLug = 2;
    Engine engine;
    engine.prepare(rate);
    engine.setSettings(settings);
    run(engine, signal);

    const auto& state = engine.snapshot();
    REQUIRE(state.lugCount == 6);
    const double meanOffset = (0.0 + 0.0 - 15.0 + 0.0 + 3.0 + 0.0) / 6.0;
    for (std::size_t lug = 0; lug < offsets.size(); ++lug)
    {
        CHECK(state.lugs[lug].measured);
        CHECK_MESSAGE(std::abs(state.lugs[lug].centsFromMean - (offsets[lug] - meanOffset)) < 2.0,
                      "lug " << lug << " reads " << state.lugs[lug].centsFromMean);
    }
    // The lug mode near the edge is the (1,1) mode, about 1.59 times the fundamental.
    CHECK(state.lugMeanHz == doctest::Approx(120.0 * 1.593).epsilon(0.01));
}

TEST_CASE("Commands restore and clear the kit")
{
    Engine engine;
    engine.prepare(48000.0);
    Command restore;
    restore.type = CommandType::RestoreKit;
    restore.kitHz[static_cast<std::size_t>(KitSlot::Tom1)] = 196.0;
    restore.kitHz[static_cast<std::size_t>(KitSlot::Tom2)] = 147.0;
    engine.apply(restore);
    CHECK(engine.snapshot().kit[static_cast<std::size_t>(KitSlot::Tom2)].hasTarget);

    engine.apply({ CommandType::ClearSlot, static_cast<int>(KitSlot::Tom2), {} });
    CHECK_FALSE(engine.snapshot().kit[static_cast<std::size_t>(KitSlot::Tom2)].measured);

    engine.apply({ CommandType::ClearKit, 0, {} });
    CHECK_FALSE(engine.snapshot().kit[static_cast<std::size_t>(KitSlot::Tom1)].measured);
}

TEST_CASE("Arming another drum starts a new average")
{
    const double rate = 48000.0;
    synth::Random random(23);
    std::vector<float> first(static_cast<std::size_t>(1.5 * rate), 0.0f);
    synth::Strike strike;
    strike.f0Hz = 150.0;
    synth::addStrike(first, static_cast<std::size_t>(0.3 * rate), rate, strike, random);

    Engine engine;
    engine.prepare(rate);
    run(engine, first);
    CHECK(engine.snapshot().averageCount == 1);

    EngineSettings settings;
    settings.slot = KitSlot::Tom2;
    engine.setSettings(settings);
    CHECK(engine.snapshot().averageCount == 0);

    std::vector<float> second(static_cast<std::size_t>(1.5 * rate), 0.0f);
    strike.f0Hz = 152.0;
    synth::addStrike(second, static_cast<std::size_t>(0.3 * rate), rate, strike, random);
    run(engine, second);
    CHECK(engine.snapshot().averageCount == 1);
    CHECK(std::abs(centsBetween(152.0, engine.snapshot().kit[static_cast<std::size_t>(KitSlot::Tom2)].measuredHz)) < 1.0);
    CHECK(std::abs(centsBetween(150.0, engine.snapshot().kit[static_cast<std::size_t>(KitSlot::Tom1)].measuredHz)) < 1.0);
}

TEST_CASE("Clipped strikes are shown but never counted")
{
    const double rate = 48000.0;
    synth::Random random(24);
    std::vector<float> signal(static_cast<std::size_t>(2.5 * rate), 0.0f);
    synth::Strike strike;
    strike.f0Hz = 150.0;
    synth::addStrike(signal, static_cast<std::size_t>(0.3 * rate), rate, strike, random);
    synth::addStrike(signal, static_cast<std::size_t>(1.0 * rate), rate, strike, random);
    // 0.9 s, so it ends exactly where the signal ends and the clip is still under a second old.
    std::vector<float> loud(static_cast<std::size_t>(0.9 * rate), 0.0f);
    strike.gain = 0.9;
    synth::addStrike(loud, static_cast<std::size_t>(0.1 * rate), rate, strike, random);
    synth::hardClip(loud, 6.0);
    std::copy(loud.begin(), loud.end(), signal.begin() + static_cast<std::ptrdiff_t>(1.6 * rate));

    Engine engine;
    engine.prepare(rate);
    run(engine, signal);
    CHECK(engine.snapshot().strikeCount == 3);
    CHECK(engine.snapshot().averageCount == 2);
    CHECK(engine.snapshot().lastStrike.clipped);
    CHECK(engine.snapshot().clipping);
}
