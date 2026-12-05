#pragma once

#include "Notes.h"
#include "Presets.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <string_view>

namespace drumtuna
{

enum class KitSlot
{
    Kick,
    Snare,
    Tom1,
    Tom2,
    Tom3,
    Floor1,
    Floor2
};

inline constexpr int numKitSlots = 7;

inline std::string_view kitSlotName(KitSlot slot)
{
    static constexpr std::array<std::string_view, numKitSlots> names { "Kick", "Snare", "Tom 1", "Tom 2",
                                                                       "Tom 3", "Floor 1", "Floor 2" };
    return names[static_cast<std::size_t>(slot)];
}

inline bool isTom(KitSlot slot)
{
    return slot >= KitSlot::Tom1;
}

inline DrumType drumTypeFor(KitSlot slot)
{
    switch (slot)
    {
        case KitSlot::Kick: return DrumType::Kick;
        case KitSlot::Snare: return DrumType::Snare;
        case KitSlot::Tom1:
        case KitSlot::Tom2:
        case KitSlot::Tom3: return DrumType::RackTom;
        case KitSlot::Floor1:
        case KitSlot::Floor2: return DrumType::FloorTom;
    }
    return DrumType::RackTom;
}

enum class IntervalScheme
{
    Fourths,
    MajorThirds,
    MinorThirds,
    MajorChord,
    MinorChord,
    Fifths
};

inline constexpr int numIntervalSchemes = 6;

// Semitones between a tom and the next lower one, counting steps from the highest tom down.
inline int intervalStep(IntervalScheme scheme, int step)
{
    static constexpr std::array<int, 3> major { 5, 3, 4 }; // down a major chord: C, G, E, C
    static constexpr std::array<int, 3> minor { 5, 4, 3 }; // down a minor chord: C, G, Eb, C
    const auto index = static_cast<std::size_t>(step % 3);
    switch (scheme)
    {
        case IntervalScheme::Fourths: return 5;
        case IntervalScheme::MajorThirds: return 4;
        case IntervalScheme::MinorThirds: return 3;
        case IntervalScheme::MajorChord: return major[index];
        case IntervalScheme::MinorChord: return minor[index];
        case IntervalScheme::Fifths: return 7;
    }
    return 5;
}

struct SlotTarget
{
    bool measured = false;
    double measuredHz = 0.0;
    bool hasTarget = false;
    double targetHz = 0.0;
    double centsFromTarget = 0.0;
    bool outOfRange = false;
};

// Suggests a pitch for every measured tom so that neighbouring toms sit a musical interval apart.
// The reference tom anchors the chain; with snapToNotes it first moves to the nearest note.
// Only measured toms take part, ordered from Tom 1 (highest) to Floor 2 (lowest).
inline std::array<SlotTarget, numKitSlots> planIntervals(const std::array<double, numKitSlots>& measuredHz, KitSlot reference,
                                                         IntervalScheme scheme, bool snapToNotes, double a4Hz)
{
    std::array<SlotTarget, numKitSlots> plan {};
    for (std::size_t i = 0; i < plan.size(); ++i)
    {
        plan[i].measured = isValidFrequency(measuredHz[i]);
        plan[i].measuredHz = plan[i].measured ? measuredHz[i] : 0.0;
    }

    const auto referenceIndex = static_cast<std::size_t>(reference);
    if (! isTom(reference) || ! plan[referenceIndex].measured)
        return plan;

    std::array<std::size_t, numKitSlots> chain {};
    int chainLength = 0;
    int referencePosition = 0;
    for (auto slot = static_cast<std::size_t>(KitSlot::Tom1); slot < plan.size(); ++slot)
    {
        if (! plan[slot].measured)
            continue;
        if (slot == referenceIndex)
            referencePosition = chainLength;
        chain[static_cast<std::size_t>(chainLength++)] = slot;
    }

    double referenceMidi = hzToMidi(plan[referenceIndex].measuredHz, a4Hz);
    if (snapToNotes)
        referenceMidi = std::round(referenceMidi);

    for (int position = 0; position < chainLength; ++position)
    {
        double midi = referenceMidi;
        for (int step = position; step < referencePosition; ++step)
            midi += intervalStep(scheme, step);
        for (int step = referencePosition; step < position; ++step)
            midi -= intervalStep(scheme, step);

        const auto slot = chain[static_cast<std::size_t>(position)];
        auto& target = plan[slot];
        target.hasTarget = true;
        target.targetHz = midiToHz(midi, a4Hz);
        target.centsFromTarget = centsBetween(target.targetHz, target.measuredHz);
        const auto& preset = presetFor(drumTypeFor(static_cast<KitSlot>(slot)));
        target.outOfRange = target.targetHz < preset.fMinHz || target.targetHz > preset.fMaxHz;
    }
    return plan;
}

} // namespace drumtuna
