#pragma once

#include "AnalysisWorker.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <mutex>
#include <optional>

namespace drumtuna::plugin
{

// Passes audio through untouched and feeds a copy to the analysis thread.
class DrumTunaProcessor final : public juce::AudioProcessor
{
public:
    DrumTunaProcessor();
    ~DrumTunaProcessor() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void prepareToPlay (double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DrumTuna"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destination) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getParameters() { return parameters; }
    AnalysisWorker& getWorker() { return worker; }

private:
    static BusesProperties makeBuses();

    juce::AudioProcessorValueTreeState parameters;
    AnalysisWorker worker { parameters };
    std::atomic<float>* inputChannel = nullptr;
    std::vector<float> mono;

    // A kit restored from a project, kept until the engine has applied it, so that saving right
    // after loading never loses it.
    std::mutex restoreMutex;
    std::optional<Command> pendingRestore;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumTunaProcessor)
};

} // namespace drumtuna::plugin
