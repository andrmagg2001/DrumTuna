#include <doctest.h>

#include <drumtuna/Notes.h>

using namespace drumtuna;

TEST_CASE("Hz to note and cents")
{
    const auto a4 = nearestNote(440.0);
    CHECK(a4.midi == 69);
    CHECK(a4.cents == doctest::Approx(0.0).epsilon(1e-9));

    const auto sharp = nearestNote(445.0);
    CHECK(sharp.midi == 69);
    CHECK(sharp.cents == doctest::Approx(19.56).epsilon(0.001));

    const auto aSharp = nearestNote(466.16);
    CHECK(aSharp.midi == 70);
    CHECK(noteName(aSharp.midi) == "A#");
    CHECK(noteName(aSharp.midi, NoteNaming::Solfege) == "La#");
    CHECK(std::abs(aSharp.cents) < 0.1);
}

TEST_CASE("Octaves follow scientific pitch notation")
{
    CHECK(noteOctave(60) == 4);
    CHECK(noteOctave(69) == 4);
    CHECK(noteOctave(59) == 3);
    CHECK(noteOctave(0) == -1);
    CHECK(noteName(43) == "G");
    CHECK(noteOctave(43) == 2);
}

TEST_CASE("Reference pitch moves every note")
{
    CHECK(nearestNote(442.0, 442.0).cents == doctest::Approx(0.0).epsilon(1e-9));
    CHECK(midiToHz(69.0, 442.0) == doctest::Approx(442.0));
    CHECK(centsBetween(196.0, 146.832) == doctest::Approx(-500.0).epsilon(0.001));
}

TEST_CASE("Invalid frequencies are rejected")
{
    CHECK_FALSE(isValidFrequency(0.0));
    CHECK_FALSE(isValidFrequency(-10.0));
    CHECK_FALSE(isValidFrequency(std::nan("")));
    CHECK(isValidFrequency(55.0));
}
