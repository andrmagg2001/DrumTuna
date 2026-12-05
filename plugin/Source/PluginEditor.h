#pragma once

#include "PluginProcessor.h"

#include <juce_gui_extra/juce_gui_extra.h>

namespace drumtuna::plugin
{

// The interface is a web page (ui/) in a WebView. Parameters reach it through JUCE relays, actions
// come back as native functions, and the engine state is pushed as a "state" event 30 times a second.
class DrumTunaEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DrumTunaEditor (DrumTunaProcessor& processor);
    ~DrumTunaEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    static constexpr int defaultWidth = 880;
    static constexpr int defaultHeight = 560;

#if DRUMTUNA_EDITOR_CHECK
    juce::WebBrowserComponent& getBrowserForTests() { return browser; }
#endif

private:
    // Only our own page may load; anything else is refused.
    class Browser final : public juce::WebBrowserComponent
    {
    public:
        using WebBrowserComponent::WebBrowserComponent;
        bool pageAboutToLoad (const juce::String& newUrl) override;
    };

    void timerCallback() override;
    juce::var currentState();
    juce::WebBrowserComponent::Options makeOptions();
    void sendCommand (CommandType type, int index = 0);

    DrumTunaProcessor& owner;

    juce::WebComboBoxRelay drumRelay { "drum" };
    juce::WebComboBoxRelay modeRelay { "mode" };
    juce::WebSliderRelay lugCountRelay { "lugCount" };
    juce::WebSliderRelay strikesPerLugRelay { "strikesPerLug" };
    juce::WebSliderRelay averageRelay { "average" };
    juce::WebSliderRelay thresholdRelay { "threshold" };
    juce::WebComboBoxRelay inputRelay { "input" };
    juce::WebComboBoxRelay slotRelay { "slot" };
    juce::WebComboBoxRelay referenceRelay { "reference" };
    juce::WebComboBoxRelay schemeRelay { "scheme" };
    juce::WebToggleButtonRelay snapRelay { "snap" };
    juce::WebSliderRelay a4Relay { "a4" };
    juce::WebComboBoxRelay notationRelay { "notation" };

    Browser browser;

    // Created once the page has loaded: an attachment pushes every parameter change to the page,
    // and a page still loading has nowhere to receive it.
    struct Attachments;
    std::unique_ptr<Attachments> attachments;

    EngineSnapshot snapshot;
    bool pageReady = false; // message thread only

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumTunaEditor)
};

} // namespace drumtuna::plugin
