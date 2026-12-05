#pragma once

#include <drumtuna/Engine.h>

#include <juce_core/juce_core.h>

namespace drumtuna::plugin
{

// The "state" event sent to the web interface. Format documented in docs/ui-contract.md.
juce::var makeStateMessage (const EngineSnapshot& snapshot, double a4Hz, std::uint64_t droppedSamples);

} // namespace drumtuna::plugin
