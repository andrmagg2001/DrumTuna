// Drives the processor like a host does: bus layouts, blocks of audio, parameters and saved state.

#include "Parameters.h"
#include "PluginProcessor.h"
#include "StateMessage.h"
#include "synth/Synth.h"

#include <juce_events/juce_events.h>

#include <chrono>
#include <cstdio>
#include <thread>

using namespace drumtuna;
using namespace drumtuna::plugin;

namespace
{

int failures = 0;

void check (bool condition, const juce::String& what)
{
    std::printf ("%s  %s\n", condition ? "ok  " : "FAIL", what.toRawUTF8());
    if (! condition)
        ++failures;
}

bool setLayout (DrumTunaProcessor& processor, const juce::AudioChannelSet& input, const juce::AudioChannelSet& output)
{
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add (input);
    layout.outputBuses.add (output);
    return processor.setBusesLayout (layout);
}

void process (DrumTunaProcessor& processor, juce::AudioBuffer<float>& audio, int blockSize)
{
    juce::MidiBuffer midi;
    for (int start = 0; start < audio.getNumSamples(); start += blockSize)
    {
        const auto n = juce::jmin (blockSize, audio.getNumSamples() - start);
        juce::AudioBuffer<float> block (audio.getArrayOfWritePointers(), audio.getNumChannels(), start, n);
        processor.processBlock (block, midi);
    }
}

EngineSnapshot waitForStrikes (DrumTunaProcessor& processor, std::uint64_t strikes)
{
    EngineSnapshot snapshot;
    for (int attempt = 0; attempt < 400; ++attempt)
    {
        processor.getWorker().readSnapshot (snapshot);
        if (snapshot.strikeCount >= strikes)
            break;
        std::this_thread::sleep_for (std::chrono::milliseconds (10));
    }
    return snapshot;
}

// Four center strikes on a 150 Hz tom, 0.7 s apart.
std::vector<float> tomStrikes (double rate, double hz = 150.0)
{
    synth::Random random (42);
    std::vector<float> signal (static_cast<std::size_t> (3.5 * rate), 0.0f);
    for (int i = 0; i < 4; ++i)
    {
        synth::Strike strike;
        strike.f0Hz = hz;
        strike.modes = synth::membraneModes (random, synth::centerStrike (random), 0.4, 0.03);
        strike.attackNoise = 0.3;
        synth::addStrike (signal, static_cast<std::size_t> ((0.3 + 0.7 * i) * rate), rate, strike, random);
    }
    return signal;
}

void testLayouts()
{
    DrumTunaProcessor processor;
    const auto mono = juce::AudioChannelSet::mono();
    const auto stereo = juce::AudioChannelSet::stereo();
    check (setLayout (processor, stereo, stereo), "stereo to stereo is supported");
    check (setLayout (processor, mono, mono), "mono to mono is supported");
    check (setLayout (processor, mono, stereo), "mono to stereo is supported");
    check (! setLayout (processor, stereo, mono), "stereo to mono is refused");
    check (! setLayout (processor, juce::AudioChannelSet::create5point1(), juce::AudioChannelSet::create5point1()), "5.1 is refused");
}

void testPassThrough()
{
    for (const int blockSize : { 1, 64, 441, 512, 4096 })
    {
        DrumTunaProcessor processor;
        setLayout (processor, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
        processor.prepareToPlay (44100.0, 512);

        juce::Random random (7);
        juce::AudioBuffer<float> audio (2, 44100);
        for (int channel = 0; channel < 2; ++channel)
            for (int i = 0; i < audio.getNumSamples(); ++i)
                audio.setSample (channel, i, random.nextFloat() * 2.0f - 1.0f);
        juce::AudioBuffer<float> original (audio);

        process (processor, audio, blockSize);
        bool identical = true;
        for (int channel = 0; channel < 2; ++channel)
            identical = identical && std::memcmp (audio.getReadPointer (channel), original.getReadPointer (channel),
                                                  sizeof (float) * static_cast<size_t> (audio.getNumSamples())) == 0;
        check (identical, "audio passes bit for bit, block size " + juce::String (blockSize));
        processor.releaseResources();
    }
}

void testMonoToStereo()
{
    DrumTunaProcessor processor;
    setLayout (processor, juce::AudioChannelSet::mono(), juce::AudioChannelSet::stereo());
    processor.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> audio (2, 1024);
    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        audio.setSample (0, i, std::sin (static_cast<float> (i) * 0.05f));
        audio.setSample (1, i, 123.0f); // whatever the host left there
    }
    process (processor, audio, 256);
    bool copied = true;
    for (int i = 0; i < audio.getNumSamples(); ++i)
        copied = copied && juce::exactlyEqual (audio.getSample (1, i), audio.getSample (0, i));
    check (copied, "a mono input reaches both outputs");
    processor.releaseResources();
}

void testAnalysis (double rate)
{
    DrumTunaProcessor processor;
    setLayout (processor, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
    processor.prepareToPlay (rate, 512);

    const auto signal = tomStrikes (rate);
    juce::AudioBuffer<float> audio (2, static_cast<int> (signal.size()));
    for (int channel = 0; channel < 2; ++channel)
        audio.copyFrom (channel, 0, signal.data(), static_cast<int> (signal.size()));
    process (processor, audio, 512);

    const auto snapshot = waitForStrikes (processor, 4);
    check (snapshot.strikeCount == 4, "four strikes detected at " + juce::String (rate) + " Hz");
    check (snapshot.averageCount == 4 && std::abs (centsBetween (150.0, snapshot.averageHz)) < 3.0,
           "average within 3 cents at " + juce::String (rate) + " Hz: " + juce::String (snapshot.averageHz, 3) + " Hz");
    check (snapshot.kit[static_cast<std::size_t> (KitSlot::Tom1)].measured, "the strike went to the Tom 1 slot");

    const auto message = makeStateMessage (snapshot, 440.0, 0);
    check (static_cast<int> (message["v"]) == 1 && message["average"]["pitch"]["midi"].isInt(), "state message carries the average");
    processor.releaseResources();
}

void testInputChoice()
{
    // The strike is only on the right channel; listening to the left must find nothing.
    DrumTunaProcessor processor;
    setLayout (processor, juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo());
    processor.getParameters().getParameter (ids::input)->setValueNotifyingHost (
        processor.getParameters().getParameter (ids::input)->convertTo0to1 (1.0f));
    processor.prepareToPlay (48000.0, 512);

    const auto signal = tomStrikes (48000.0);
    juce::AudioBuffer<float> audio (2, static_cast<int> (signal.size()));
    audio.clear();
    audio.copyFrom (1, 0, signal.data(), static_cast<int> (signal.size()));
    process (processor, audio, 512);
    std::this_thread::sleep_for (std::chrono::milliseconds (300));
    EngineSnapshot snapshot;
    processor.getWorker().readSnapshot (snapshot);
    check (snapshot.strikeCount == 0, "input set to Left ignores the right channel");
    processor.releaseResources();
}

void testState()
{
    juce::MemoryBlock saved;
    {
        DrumTunaProcessor processor;
        auto& parameters = processor.getParameters();
        parameters.getParameter (ids::drum)->setValueNotifyingHost (parameters.getParameter (ids::drum)->convertTo0to1 (3.0f));
        parameters.getParameter (ids::a4)->setValueNotifyingHost (parameters.getParameter (ids::a4)->convertTo0to1 (442.0f));
        processor.prepareToPlay (48000.0, 512);

        const auto signal = tomStrikes (48000.0, 98.0);
        juce::AudioBuffer<float> audio (2, static_cast<int> (signal.size()));
        for (int channel = 0; channel < 2; ++channel)
            audio.copyFrom (channel, 0, signal.data(), static_cast<int> (signal.size()));
        process (processor, audio, 512);
        waitForStrikes (processor, 4);
        processor.getStateInformation (saved);
        processor.releaseResources();
    }

    DrumTunaProcessor restored;
    restored.setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    auto& parameters = restored.getParameters();
    check (juce::roundToInt (parameters.getRawParameterValue (ids::drum)->load()) == 3, "drum restored");
    check (std::abs (parameters.getRawParameterValue (ids::a4)->load() - 442.0f) < 0.05f, "A4 restored");

    // Saved again before the engine ever ran: the kit must survive.
    juce::MemoryBlock savedAgain;
    restored.getStateInformation (savedAgain);
    const auto xml = juce::AudioProcessor::getXmlFromBinary (savedAgain.getData(), static_cast<int> (savedAgain.getSize()));
    const double tom1 = xml != nullptr && xml->getChildByName ("Kit") != nullptr ? xml->getChildByName ("Kit")->getDoubleAttribute ("slot2") : 0.0;
    check (std::abs (centsBetween (98.0, tom1)) < 3.0, "kit survives a save right after loading: " + juce::String (tom1, 3) + " Hz");

    restored.prepareToPlay (48000.0, 512);
    EngineSnapshot snapshot;
    for (int attempt = 0; attempt < 200; ++attempt)
    {
        restored.getWorker().readSnapshot (snapshot);
        if (snapshot.kit[static_cast<std::size_t> (KitSlot::Tom1)].measured)
            break;
        std::this_thread::sleep_for (std::chrono::milliseconds (10));
    }
    check (std::abs (centsBetween (98.0, snapshot.kit[static_cast<std::size_t> (KitSlot::Tom1)].measuredHz)) < 3.0,
           "kit restored into the engine");
    restored.releaseResources();
}

} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    testLayouts();
    testPassThrough();
    testMonoToStereo();
    for (const double rate : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        testAnalysis (rate);
    testInputChoice();
    testState();
    std::printf ("\n%s\n", failures == 0 ? "All plugin tests passed." : "Some plugin tests FAILED.");
    return failures == 0 ? 0 : 1;
}
