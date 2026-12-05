#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace drumtuna::plugin
{

// Parameter IDs. They are stored in DAW projects: never rename them.
namespace ids
{
inline constexpr auto drum = "drum";
inline constexpr auto mode = "mode";
inline constexpr auto lugCount = "lugCount";
inline constexpr auto strikesPerLug = "strikesPerLug";
inline constexpr auto average = "average";
inline constexpr auto threshold = "threshold";
inline constexpr auto input = "input";
inline constexpr auto slot = "slot";
inline constexpr auto reference = "reference";
inline constexpr auto scheme = "scheme";
inline constexpr auto snap = "snap";
inline constexpr auto a4 = "a4";
inline constexpr auto notation = "notation";
} // namespace ids

enum class InputChannel
{
    Mix,
    Left,
    Right
};

// The reference slot lists only toms; its index is offset from KitSlot::Tom1.
inline constexpr int firstTomSlot = 2;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

} // namespace drumtuna::plugin
