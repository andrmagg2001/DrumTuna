#include "PluginProcessor.h"

#include "Parameters.h"
#include "PluginEditor.h"

namespace drumtuna::plugin
{

namespace
{

const juce::Identifier stateType { "DrumTuna" };
const juce::Identifier kitType { "Kit" };

juce::Identifier slotProperty (int slot)
{
    return juce::Identifier { "slot" + juce::String (slot) };
}

} // namespace

// As a Standalone app there is nothing to pass the audio to, and an output would only invite a
// feedback loop (which also makes JUCE mute the input). So the app is input only.
juce::AudioProcessor::BusesProperties DrumTunaProcessor::makeBuses()
{
    const auto stereo = juce::AudioChannelSet::stereo();
    if (juce::PluginHostType::getPluginLoadedAs() == wrapperType_Standalone)
        return BusesProperties().withInput ("Input", stereo, true);
    return BusesProperties().withInput ("Input", stereo, true).withOutput ("Output", stereo, true);
}

DrumTunaProcessor::DrumTunaProcessor()
    : AudioProcessor (makeBuses()), parameters (*this, nullptr, stateType, createParameterLayout())
{
    inputChannel = parameters.getRawParameterValue (ids::input);
}

DrumTunaProcessor::~DrumTunaProcessor() = default;

bool DrumTunaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    const auto monoSet = juce::AudioChannelSet::mono();
    const auto stereoSet = juce::AudioChannelSet::stereo();

    if (input != monoSet && input != stereoSet)
        return false;
    if (output.isDisabled())
        return layouts.outputBuses.isEmpty();
    return output == input || (input == monoSet && output == stereoSet);
}

void DrumTunaProcessor::prepareToPlay (double sampleRate, int maximumBlockSize)
{
    mono.assign (static_cast<std::size_t> (juce::jmax (512, maximumBlockSize)), 0.0f);
    worker.prepare (sampleRate);
}

void DrumTunaProcessor::releaseResources()
{
    worker.release();
}

void DrumTunaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();

    const auto numInputs = getTotalNumInputChannels();
    const auto numOutputs = getTotalNumOutputChannels();
    const auto numSamples = buffer.getNumSamples();

    // The audio passes through untouched. A mono input feeding a stereo output goes to both sides.
    if (numInputs == 1)
        for (int channel = 1; channel < numOutputs; ++channel)
            buffer.copyFrom (channel, 0, buffer, 0, 0, numSamples);
    else
        for (int channel = numInputs; channel < numOutputs; ++channel)
            buffer.clear (channel, 0, numSamples);

    if (numInputs == 0 || numSamples == 0 || mono.empty())
        return;

    const auto choice = static_cast<InputChannel> (juce::roundToInt (inputChannel->load (std::memory_order_relaxed)));
    const auto* left = buffer.getReadPointer (0);
    const auto* right = buffer.getReadPointer (juce::jmin (1, numInputs - 1));
    const auto chunkSize = static_cast<int> (mono.size());

    for (int start = 0; start < numSamples; start += chunkSize)
    {
        const auto n = juce::jmin (chunkSize, numSamples - start);
        for (int i = 0; i < n; ++i)
        {
            const auto l = left[start + i];
            const auto r = right[start + i];
            mono[static_cast<std::size_t> (i)] = choice == InputChannel::Left ? l : choice == InputChannel::Right ? r : 0.5f * (l + r);
        }
        worker.pushSamples (mono.data(), n);
    }
}

juce::AudioProcessorEditor* DrumTunaProcessor::createEditor()
{
    return new DrumTunaEditor (*this);
}

void DrumTunaProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    EngineSnapshot snapshot;
    worker.readSnapshot (snapshot);

    std::array<double, numKitSlots> kit {};
    for (std::size_t slot = 0; slot < kit.size(); ++slot)
        kit[slot] = snapshot.kit[slot].measuredHz;

    {
        const std::lock_guard lock { restoreMutex };
        if (pendingRestore.has_value() && pendingRestore->id > snapshot.lastCommandId)
            kit = pendingRestore->kitHz;
    }

    auto state = parameters.copyState();
    juce::ValueTree kitTree { kitType };
    for (std::size_t slot = 0; slot < kit.size(); ++slot)
        kitTree.setProperty (slotProperty (static_cast<int> (slot)), kit[slot], nullptr);
    state.removeChild (state.getChildWithName (kitType), nullptr);
    state.appendChild (kitTree, nullptr);

    if (const auto xml = state.createXml())
        copyXmlToBinary (*xml, destination);
}

void DrumTunaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (stateType))
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    Command restore;
    restore.type = CommandType::RestoreKit;
    const auto kitTree = state.getChildWithName (kitType);
    for (std::size_t slot = 0; slot < restore.kitHz.size(); ++slot)
    {
        const double hz = kitTree.getProperty (slotProperty (static_cast<int> (slot)), 0.0);
        restore.kitHz[slot] = std::isfinite (hz) && hz > 0.0 ? hz : 0.0;
    }
    state.removeChild (kitTree, nullptr);
    parameters.replaceState (state);

    const std::lock_guard lock { restoreMutex };
    restore.id = worker.send (restore);
    pendingRestore = restore;
}

} // namespace drumtuna::plugin

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new drumtuna::plugin::DrumTunaProcessor();
}
