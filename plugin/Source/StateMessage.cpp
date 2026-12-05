#include "StateMessage.h"

#include <drumtuna/Notes.h>

namespace drumtuna::plugin
{

namespace
{

using Object = juce::DynamicObject;

// Rounded so the JSON stays small; the interface never shows more digits than this.
double round (double value, double step)
{
    return std::isfinite (value) ? std::round (value / step) * step : 0.0;
}

// Frequency with its nearest note and the offset from it.
juce::var pitch (double hz, double a4Hz)
{
    if (! isValidFrequency (hz))
        return {};

    const auto note = nearestNote (hz, a4Hz);
    auto* object = new Object();
    object->setProperty ("hz", round (hz, 0.001));
    object->setProperty ("midi", note.midi);
    object->setProperty ("cents", round (note.cents, 0.01));
    return object;
}

} // namespace

juce::var makeStateMessage (const EngineSnapshot& s, double a4Hz, std::uint64_t droppedSamples)
{
    auto* root = new Object();
    root->setProperty ("v", 1);
    root->setProperty ("time", round (s.timeSec, 0.001));
    root->setProperty ("level", round (s.inputLevelDb, 0.1));
    root->setProperty ("floor", round (s.noiseFloorDb, 0.1));
    root->setProperty ("clipping", s.clipping);
    root->setProperty ("capturing", s.capturing);
    root->setProperty ("strikes", static_cast<juce::int64> (s.strikeCount));
    root->setProperty ("dropped", static_cast<juce::int64> (droppedSamples));

    auto* last = new Object();
    last->setProperty ("valid", s.lastStrike.valid);
    last->setProperty ("pitch", s.lastStrike.valid ? pitch (s.lastStrike.hz, a4Hz) : juce::var());
    last->setProperty ("confidence", round (s.lastStrike.confidence, 0.01));
    last->setProperty ("level", round (s.lastStrike.levelDb, 0.1));
    last->setProperty ("clipped", s.lastStrike.clipped);
    last->setProperty ("glide", s.lastStrike.glideCorrected);
    last->setProperty ("time", round (s.lastStrike.timeSec, 0.001));
    root->setProperty ("last", last);

    auto* average = new Object();
    average->setProperty ("count", s.averageCount);
    average->setProperty ("capacity", s.averageCapacity);
    average->setProperty ("pitch", s.averageCount > 0 ? pitch (s.averageHz, a4Hz) : juce::var());
    average->setProperty ("spread", round (s.averageSpreadCents, 0.01));
    juce::Array<juce::var> strikes;
    for (int i = 0; i < s.averageCount; ++i)
        strikes.add (round (s.averageStrikesHz[static_cast<std::size_t> (i)], 0.001));
    average->setProperty ("strikes", strikes);
    root->setProperty ("average", average);

    auto* lugs = new Object();
    lugs->setProperty ("count", s.lugCount);
    lugs->setProperty ("current", s.currentLug);
    lugs->setProperty ("perLug", s.strikesPerLug);
    lugs->setProperty ("mean", s.lugMeanHz > 0.0 ? pitch (s.lugMeanHz, a4Hz) : juce::var());
    lugs->setProperty ("spread", round (s.lugSpreadCents, 0.01));
    juce::Array<juce::var> lugItems;
    for (int lug = 0; lug < s.lugCount; ++lug)
    {
        const auto& state = s.lugs[static_cast<std::size_t> (lug)];
        auto* item = new Object();
        item->setProperty ("measured", state.measured);
        item->setProperty ("hz", round (state.hz, 0.001));
        item->setProperty ("cents", round (state.centsFromMean, 0.01));
        item->setProperty ("strikes", state.strikes);
        item->setProperty ("spread", round (state.spreadCents, 0.01));
        lugItems.add (item);
    }
    lugs->setProperty ("items", lugItems);
    root->setProperty ("lugs", lugs);

    juce::Array<juce::var> kit;
    for (const auto& slot : s.kit)
    {
        auto* item = new Object();
        item->setProperty ("pitch", slot.measured ? pitch (slot.measuredHz, a4Hz) : juce::var());
        if (slot.hasTarget)
        {
            auto* target = new Object();
            target->setProperty ("pitch", pitch (slot.targetHz, a4Hz));
            target->setProperty ("offset", round (slot.centsFromTarget, 0.01));
            target->setProperty ("outOfRange", slot.outOfRange);
            item->setProperty ("target", target);
        }
        else
        {
            item->setProperty ("target", juce::var());
        }
        kit.add (item);
    }
    root->setProperty ("kit", kit);
    return root;
}

} // namespace drumtuna::plugin
