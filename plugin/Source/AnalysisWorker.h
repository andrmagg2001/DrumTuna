#pragma once

#include <drumtuna/Engine.h>
#include <drumtuna/LatestValue.h>
#include <drumtuna/SpscQueue.h>

#include <juce_audio_processors/juce_audio_processors.h>

#include <mutex>

namespace drumtuna::plugin
{

// Runs the analysis engine on its own thread. The audio thread only pushes samples into a lock-free
// queue; settings come from the parameters, commands from the editor, and the latest engine state
// is published lock-free for whoever wants to read it.
class AnalysisWorker : private juce::Thread
{
public:
    explicit AnalysisWorker (juce::AudioProcessorValueTreeState& parameters);
    ~AnalysisWorker() override;

    // Message thread, while the audio is stopped.
    void prepare (double sampleRate);
    void release();

    // Audio thread: wait-free.
    void pushSamples (const float* samples, int numSamples) noexcept;

    // Any thread except the audio thread. Returns the id given to the command.
    std::uint64_t send (Command command);
    void readSnapshot (EngineSnapshot& out);
    std::uint64_t droppedSamples() const noexcept { return samples.droppedCount(); }

private:
    void run() override;
    EngineSettings readSettings() const;

    juce::AudioProcessorValueTreeState& parameters;
    Engine engine;
    SpscQueue<float> samples;
    SpscQueue<Command> commands;
    LatestValue<EngineSnapshot> latest;
    std::mutex sendMutex;
    std::uint64_t nextCommandId = 0;
    std::mutex readMutex;

    std::atomic<float>* drum = nullptr;
    std::atomic<float>* mode = nullptr;
    std::atomic<float>* lugCount = nullptr;
    std::atomic<float>* strikesPerLug = nullptr;
    std::atomic<float>* average = nullptr;
    std::atomic<float>* threshold = nullptr;
    std::atomic<float>* slot = nullptr;
    std::atomic<float>* reference = nullptr;
    std::atomic<float>* scheme = nullptr;
    std::atomic<float>* snap = nullptr;
    std::atomic<float>* a4 = nullptr;
};

} // namespace drumtuna::plugin
