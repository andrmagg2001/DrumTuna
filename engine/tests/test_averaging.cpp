#include <doctest.h>

#include "synth/Synth.h"

#include <drumtuna/LugSession.h>
#include <drumtuna/StrikeAverager.h>

#include <cmath>

using namespace drumtuna;

namespace
{

double shifted(double hz, double cents)
{
    return hz * std::exp2(cents / 1200.0);
}

} // namespace

TEST_CASE("Average of noisy strikes, with an outlier rejected")
{
    synth::Random random(7);
    StrikeAverager averager;
    averager.setLength(8);
    for (int i = 0; i < 7; ++i)
        CHECK(averager.add(shifted(150.0, 3.0 * random.gaussian())));
    CHECK_FALSE(averager.add(shifted(150.0, 40.0)));
    CHECK(averager.count() == 7);
    CHECK(std::abs(centsBetween(150.0, averager.averageHz())) < 2.5);
    CHECK(averager.spreadCents() < 6.0);
}

TEST_CASE("Retuning starts a new average after two consistent strikes")
{
    StrikeAverager averager;
    averager.setLength(5);
    for (int i = 0; i < 4; ++i)
        averager.add(150.0);
    CHECK_FALSE(averager.add(shifted(150.0, 120.0)));
    CHECK(averager.count() == 4);
    CHECK(averager.add(shifted(150.0, 121.0)));
    CHECK(averager.count() == 2);
    CHECK(centsBetween(150.0, averager.averageHz()) == doctest::Approx(120.5).epsilon(0.01));
}

TEST_CASE("Only the last N strikes count")
{
    StrikeAverager averager;
    averager.setLength(3);
    for (const double cents : { 0.0, 2.0, 4.0, 6.0, 8.0 })
        averager.add(shifted(200.0, cents));
    CHECK(averager.count() == 3);
    CHECK(centsBetween(200.0, averager.averageHz()) == doctest::Approx(6.0).epsilon(0.001));
}

TEST_CASE("Lug session recovers the offset of every lug")
{
    const std::array<double, 6> offsets { 0.0, 6.0, -4.0, 2.0, -8.0, 0.0 };
    const double meanOffset = (0.0 + 6.0 - 4.0 + 2.0 - 8.0 + 0.0) / 6.0;
    synth::Random random(8);

    LugSession session;
    session.configure(6, 2);
    session.reset();
    for (std::size_t lug = 0; lug < offsets.size(); ++lug)
    {
        CHECK(session.currentLug() == static_cast<int>(lug));
        session.add(shifted(300.0, offsets[lug] + 0.5 * random.gaussian()));
        session.add(shifted(300.0, offsets[lug] + 0.5 * random.gaussian()));
    }

    CHECK(session.currentLug() == 0);
    for (std::size_t lug = 0; lug < offsets.size(); ++lug)
    {
        const auto& state = session.states()[lug];
        CHECK(state.measured);
        CHECK(state.strikes == 2);
        CHECK(std::abs(state.centsFromMean - (offsets[lug] - meanOffset)) < 1.5);
    }
    CHECK(session.spreadCents() == doctest::Approx(14.0).epsilon(0.15));
}

TEST_CASE("Coming back to a lug measures it again from scratch")
{
    LugSession session;
    session.configure(4, 1);
    session.reset();
    for (const double hz : { 300.0, 302.0, 298.0, 301.0 })
        session.add(hz);
    CHECK(session.currentLug() == 0);
    CHECK(session.states()[0].hz == doctest::Approx(300.0));

    session.add(305.0); // lug 0 after the key was turned
    CHECK(session.states()[0].hz == doctest::Approx(305.0));
    CHECK(session.states()[0].strikes == 1);
    CHECK(session.currentLug() == 1);
}

TEST_CASE("The average lists its strikes, oldest first")
{
    StrikeAverager averager;
    averager.setLength(3);
    for (const double hz : { 100.0, 100.1, 100.2, 100.3 })
        CHECK(averager.add(hz));
    std::array<double, StrikeAverager::maxStrikes> strikes {};
    REQUIRE(averager.strikesHz(strikes) == 3);
    CHECK(strikes[0] == doctest::Approx(100.1));
    CHECK(strikes[2] == doctest::Approx(100.3));
}
