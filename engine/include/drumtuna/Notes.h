#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <string_view>

namespace drumtuna
{

inline constexpr double defaultA4Hz = 440.0;

inline bool isValidFrequency(double hz)
{
    return std::isfinite(hz) && hz > 0.0;
}

inline double hzToMidi(double hz, double a4Hz = defaultA4Hz)
{
    return 69.0 + 12.0 * std::log2(hz / a4Hz);
}

inline double midiToHz(double midi, double a4Hz = defaultA4Hz)
{
    return a4Hz * std::exp2((midi - 69.0) / 12.0);
}

inline double centsBetween(double fromHz, double toHz)
{
    return 1200.0 * std::log2(toHz / fromHz);
}

struct NoteReading
{
    int midi = 0;
    double cents = 0.0; // offset from the nearest note, between -50 and +50
};

inline NoteReading nearestNote(double hz, double a4Hz = defaultA4Hz)
{
    const double midi = hzToMidi(hz, a4Hz);
    const double rounded = std::round(midi);
    return { static_cast<int>(rounded), (midi - rounded) * 100.0 };
}

enum class NoteNaming
{
    Letters,
    Solfege
};

inline std::string_view noteName(int midi, NoteNaming naming = NoteNaming::Letters)
{
    static constexpr std::array<std::string_view, 12> letters { "C", "C#", "D", "D#", "E", "F",
                                                                 "F#", "G", "G#", "A", "A#", "B" };
    static constexpr std::array<std::string_view, 12> solfege { "Do", "Do#", "Re", "Re#", "Mi", "Fa",
                                                                 "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    const auto pitchClass = static_cast<std::size_t>(((midi % 12) + 12) % 12);
    return naming == NoteNaming::Letters ? letters[pitchClass] : solfege[pitchClass];
}

// Scientific pitch notation: MIDI 60 is C4, MIDI 69 is A4.
inline int noteOctave(int midi)
{
    return (midi >= 0 ? midi / 12 : (midi - 11) / 12) - 1;
}

} // namespace drumtuna
