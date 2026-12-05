#include "AnalysisWorker.h"

#include "Parameters.h"

namespace drumtuna::plugin
{

AnalysisWorker::AnalysisWorker (juce::AudioProcessorValueTreeState& parametersIn)
    : juce::Thread ("DrumTuna analysis"), parameters (parametersIn)
{
    drum = parameters.getRawParameterValue (ids::drum);
    mode = parameters.getRawParameterValue (ids::mode);
    lugCount = parameters.getRawParameterValue (ids::lugCount);
    strikesPerLug = parameters.getRawParameterValue (ids::strikesPerLug);
    average = parameters.getRawParameterValue (ids::average);
    threshold = parameters.getRawParameterValue (ids::threshold);
    slot = parameters.getRawParameterValue (ids::slot);
    reference = parameters.getRawParameterValue (ids::reference);
    scheme = parameters.getRawParameterValue (ids::scheme);
    snap = parameters.getRawParameterValue (ids::snap);
    a4 = parameters.getRawParameterValue (ids::a4);

    commands.prepare (256);
    samples.prepare (1);
    engine.prepare (48000.0);
    engine.setSettings (readSettings());
    latest.publish (engine.snapshot());
}

AnalysisWorker::~AnalysisWorker()
{
    stopThread (2000);
}

void AnalysisWorker::prepare (double sampleRate)
{
    stopThread (2000);
    // About six seconds of slack: enough for offline renders that run faster than real time.
    samples.prepare (static_cast<std::size_t> (sampleRate * 6.0));
    engine.prepare (sampleRate);
    engine.setSettings (readSettings());
    latest.publish (engine.snapshot());
    startThread (juce::Thread::Priority::normal);
}

void AnalysisWorker::release()
{
    stopThread (2000);
}

void AnalysisWorker::pushSamples (const float* data, int numSamples) noexcept
{
    samples.push (data, static_cast<std::size_t> (numSamples));
}

std::uint64_t AnalysisWorker::send (Command command)
{
    const std::lock_guard lock { sendMutex };
    command.id = ++nextCommandId;
    commands.push (command);
    notify();
    return command.id;
}

void AnalysisWorker::readSnapshot (EngineSnapshot& out)
{
    const std::lock_guard lock { readMutex };
    latest.read (out);
}

EngineSettings AnalysisWorker::readSettings() const
{
    auto index = [] (const std::atomic<float>* value) { return juce::roundToInt (value->load (std::memory_order_relaxed)); };

    EngineSettings settings;
    settings.drum = static_cast<DrumType> (juce::jlimit (0, numDrumTypes - 1, index (drum)));
    settings.mode = index (mode) == 1 ? Mode::Lugs : Mode::Strike;
    settings.lugCount = index (lugCount);
    settings.strikesPerLug = index (strikesPerLug);
    settings.strikesToAverage = index (average);
    settings.thresholdDb = static_cast<double> (threshold->load (std::memory_order_relaxed));
    settings.slot = static_cast<KitSlot> (juce::jlimit (0, numKitSlots - 1, index (slot)));
    settings.referenceSlot = static_cast<KitSlot> (juce::jlimit (firstTomSlot, numKitSlots - 1, firstTomSlot + index (reference)));
    settings.scheme = static_cast<IntervalScheme> (juce::jlimit (0, numIntervalSchemes - 1, index (scheme)));
    settings.snapToNotes = index (snap) != 0;
    settings.a4Hz = static_cast<double> (a4->load (std::memory_order_relaxed));
    return settings;
}

void AnalysisWorker::run()
{
    std::vector<float> block (2048);
    while (! threadShouldExit())
    {
        engine.setSettings (readSettings());

        Command command;
        while (commands.pop (&command, 1) == 1)
            engine.apply (command);

        bool processed = false;
        for (auto n = samples.pop (block.data(), block.size()); n > 0; n = samples.pop (block.data(), block.size()))
        {
            engine.process (block.data(), n);
            processed = true;
        }

        latest.publish (engine.snapshot());

        if (! processed)
            wait (5);
    }
}

} // namespace drumtuna::plugin
