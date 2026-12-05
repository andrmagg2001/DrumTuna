// Opens the real editor in a window, plays synthetic tom strikes through the processor in real time
// and reads back what the web page shows. Proves the whole chain inside the WebView: the zipped
// resources, the fonts, the JavaScript bridge, parameter relays, native functions and state events.
// Exit code 0 when everything checks out.

#include "Parameters.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "synth/Synth.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <atomic>
#include <cstdio>
#include <thread>

using namespace drumtuna;
using namespace drumtuna::plugin;

namespace
{

constexpr auto probe = R"js(JSON.stringify({
  note: document.getElementById('note')?.textContent ?? '',
  status: document.getElementById('status')?.textContent ?? '',
  armed: document.getElementById('armed-slot')?.textContent ?? '',
  drums: document.querySelectorAll('.drum').length,
  schemes: document.getElementById('scheme')?.options.length ?? 0,
  font: document.fonts.check('700 16px Archivo'),
  fontStatus: document.fonts.status,
  mode: document.getElementById('app')?.dataset.mode ?? ''
}))js";

class Check final : public juce::JUCEApplication, private juce::Timer
{
public:
    const juce::String getApplicationName() override { return "DrumTuna Editor Check"; }
    const juce::String getApplicationVersion() override { return "1.0"; }

    void initialise (const juce::String&) override
    {
        processor = std::make_unique<DrumTunaProcessor>();
        processor->prepareToPlay (48000.0, 512);
        editor.reset (processor->createEditor());

        window = std::make_unique<juce::DocumentWindow> ("DrumTuna editor check", juce::Colours::black, 0);
        window->setUsingNativeTitleBar (true);
        window->setContentNonOwned (editor.get(), true);
        window->centreWithSize (editor->getWidth(), editor->getHeight());
        window->setVisible (true);

        feeder = std::thread ([this] { feed(); });
        startTimer (500);
    }

    void shutdown() override
    {
        stopTimer();
        stopFeeding = true;
        if (feeder.joinable())
            feeder.join();
        window = nullptr;
        editor = nullptr;
        if (processor != nullptr)
            processor->releaseResources();
        processor = nullptr;
    }

    void systemRequestedQuit() override { quit(); }

private:
    // Four strikes of a 146.8 Hz tom (D3, 0 cents), paced like a real audio device.
    void feed()
    {
        synth::Random random (5);
        const double rate = 48000.0;
        std::vector<float> signal (static_cast<std::size_t> (4.0 * rate), 0.0f);
        for (int i = 0; i < 4; ++i)
        {
            synth::Strike strike;
            strike.f0Hz = 146.832;
            strike.modes = synth::membraneModes (random, synth::centerStrike (random), 0.4, 0.03);
            synth::addStrike (signal, static_cast<std::size_t> ((0.5 + 0.8 * i) * rate), rate, strike, random);
        }

        juce::AudioBuffer<float> block (2, 512);
        juce::MidiBuffer midi;
        for (std::size_t start = 0; start + 512 <= signal.size() && ! stopFeeding; start += 512)
        {
            for (int channel = 0; channel < 2; ++channel)
                block.copyFrom (channel, 0, signal.data() + start, 512);
            processor->processBlock (block, midi);
            std::this_thread::sleep_for (std::chrono::microseconds (10667));
        }
    }

    juce::WebBrowserComponent& browser() { return dynamic_cast<DrumTunaEditor&> (*editor).getBrowserForTests(); }

    void timerCallback() override
    {
        if (++ticks > 60)
            return finish (false, "timed out waiting for the page");

        browser().evaluateJavascript (probe, [this] (juce::WebBrowserComponent::EvaluationResult result) {
            if (result.getResult() == nullptr)
                return;
            const auto page = juce::JSON::parse (result.getResult()->toString());
            const auto note = page["note"].toString();
            std::printf ("page: note '%s', status '%s', armed '%s', %d drums, %d interval schemes, font %s (%s), mode %s\n",
                         note.toRawUTF8(), page["status"].toString().toRawUTF8(), page["armed"].toString().toRawUTF8(),
                         static_cast<int> (page["drums"]), static_cast<int> (page["schemes"]),
                         static_cast<bool> (page["font"]) ? "loaded" : "missing", page["fontStatus"].toString().toRawUTF8(),
                         page["mode"].toString().toRawUTF8());

            if (stage == 0 && note == "D3")
            {
                const bool ok = page["armed"].toString() == "Tom 1" && static_cast<int> (page["drums"]) == 7
                                && static_cast<int> (page["schemes"]) == 6 && static_cast<bool> (page["font"]);
                if (! ok)
                    return finish (false, "the page shows the note but not the rest of the interface");

                // Now drive a parameter from the page, as a click would.
                stage = 1;
                browser().evaluateJavascript ("document.querySelector('#mode-switch button[data-index=\"1\"]').click()");
                return;
            }

            if (stage == 1)
            {
                const auto mode = juce::roundToInt (processor->getParameters().getRawParameterValue (ids::mode)->load());
                if (mode == 1 && page["mode"].toString() == "lugs")
                    return finish (true, "note D3 shown, relays, fonts and the mode switch work");
            }
        });
    }

    void finish (bool passed, const char* message)
    {
        std::printf ("%s: %s\n", passed ? "PASS" : "FAIL", message);
        setApplicationReturnValue (passed ? 0 : 1);
        stopTimer();
        quit();
    }

    std::unique_ptr<DrumTunaProcessor> processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    std::unique_ptr<juce::DocumentWindow> window;
    std::thread feeder;
    std::atomic<bool> stopFeeding { false };
    int ticks = 0;
    int stage = 0;
};

} // namespace

START_JUCE_APPLICATION (Check)
