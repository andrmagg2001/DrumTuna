#include <doctest.h>

#include <drumtuna/IntervalPlanner.h>

using namespace drumtuna;

namespace
{

std::size_t at(KitSlot slot)
{
    return static_cast<std::size_t>(slot);
}

} // namespace

TEST_CASE("Fourths down from a G3 rack tom")
{
    std::array<double, numKitSlots> measured {};
    measured[at(KitSlot::Tom1)] = 196.0;
    measured[at(KitSlot::Tom2)] = 150.0;
    measured[at(KitSlot::Floor1)] = 105.0;

    const auto plan = planIntervals(measured, KitSlot::Tom1, IntervalScheme::Fourths, true, 440.0);
    CHECK(plan[at(KitSlot::Tom1)].targetHz == doctest::Approx(196.0).epsilon(0.001));
    CHECK(plan[at(KitSlot::Tom2)].targetHz == doctest::Approx(146.83).epsilon(0.001));
    CHECK(plan[at(KitSlot::Floor1)].targetHz == doctest::Approx(110.0).epsilon(0.001));
    CHECK(plan[at(KitSlot::Tom2)].centsFromTarget == doctest::Approx(centsBetween(146.832, 150.0)).epsilon(0.01));
    CHECK_FALSE(plan[at(KitSlot::Tom3)].hasTarget);
    CHECK_FALSE(plan[at(KitSlot::Kick)].hasTarget);
}

TEST_CASE("A lower reference pushes the toms above it up")
{
    std::array<double, numKitSlots> measured {};
    measured[at(KitSlot::Tom1)] = 200.0;
    measured[at(KitSlot::Floor1)] = 110.0;

    const auto plan = planIntervals(measured, KitSlot::Floor1, IntervalScheme::MajorChord, true, 440.0);
    CHECK(plan[at(KitSlot::Floor1)].targetHz == doctest::Approx(110.0).epsilon(0.001));
    CHECK(plan[at(KitSlot::Tom1)].targetHz == doctest::Approx(midiToHz(45.0 + 5.0)).epsilon(0.001));
}

TEST_CASE("Without snapping the reference keeps its exact pitch")
{
    std::array<double, numKitSlots> measured {};
    measured[at(KitSlot::Tom1)] = 200.0;
    measured[at(KitSlot::Tom2)] = 150.0;
    const auto plan = planIntervals(measured, KitSlot::Tom1, IntervalScheme::MinorThirds, false, 440.0);
    CHECK(plan[at(KitSlot::Tom1)].centsFromTarget == doctest::Approx(0.0));
    CHECK(centsBetween(plan[at(KitSlot::Tom2)].targetHz, 200.0) == doctest::Approx(300.0).epsilon(0.0001));
}

TEST_CASE("Targets outside a drum's range are flagged")
{
    std::array<double, numKitSlots> measured {};
    measured[at(KitSlot::Tom1)] = 75.0; // snaps to D2, 73.4 Hz
    measured[at(KitSlot::Floor1)] = 70.0; // a fifth below is G1, 49 Hz: under the floor tom range
    const auto plan = planIntervals(measured, KitSlot::Tom1, IntervalScheme::Fifths, true, 440.0);
    CHECK(plan[at(KitSlot::Floor1)].outOfRange);
    CHECK_FALSE(plan[at(KitSlot::Tom1)].outOfRange);
}

TEST_CASE("No measured reference, no targets")
{
    std::array<double, numKitSlots> measured {};
    measured[at(KitSlot::Tom2)] = 150.0;
    const auto plan = planIntervals(measured, KitSlot::Tom1, IntervalScheme::Fourths, true, 440.0);
    for (const auto& slot : plan)
        CHECK_FALSE(slot.hasTarget);
    CHECK(plan[at(KitSlot::Tom2)].measured);
}
