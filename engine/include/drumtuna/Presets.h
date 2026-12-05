#pragma once

#include "Types.h"

#include <array>
#include <cstddef>
#include <string_view>

namespace drumtuna
{

enum class DrumType
{
    Kick,
    Snare,
    RackTom,
    FloorTom
};

inline constexpr int numDrumTypes = 4;

// Indicative ranges. They are deliberately wide and should be narrowed with real recordings.
struct DrumPreset
{
    std::string_view name;
    double fMinHz;
    double fMaxHz;
    double lugFMinHz;
    double lugFMaxHz;
    double attackSkipSec;
    double windowSec;
    int defaultLugs;
};

inline const DrumPreset& presetFor(DrumType type)
{
    static constexpr std::array<DrumPreset, numDrumTypes> presets { {
        { "Kick", 35.0, 130.0, 45.0, 320.0, 0.020, 0.45, 8 },
        { "Snare", 130.0, 500.0, 180.0, 1200.0, 0.012, 0.22, 10 },
        { "Rack tom", 70.0, 350.0, 100.0, 800.0, 0.015, 0.35, 6 },
        { "Floor tom", 50.0, 200.0, 70.0, 480.0, 0.015, 0.40, 8 },
    } };
    return presets[static_cast<std::size_t>(type)];
}

inline AnalysisConfig makeConfig(DrumType type, AnalysisTarget target, double onsetThresholdDb, double lugReferenceHz = 0.0)
{
    const auto& preset = presetFor(type);
    AnalysisConfig config;
    config.target = target;
    config.fMinHz = preset.fMinHz;
    config.fMaxHz = preset.fMaxHz;
    config.lugFMinHz = preset.lugFMinHz;
    config.lugFMaxHz = preset.lugFMaxHz;
    config.lugReferenceHz = lugReferenceHz;
    config.attackSkipSec = preset.attackSkipSec;
    config.windowSec = preset.windowSec;
    config.onsetThresholdDb = onsetThresholdDb;
    return config;
}

} // namespace drumtuna
