#include "PluginEditor.h"

#include "Parameters.h"
#include "StateMessage.h"
#include "WebUi.h"

namespace drumtuna::plugin
{

namespace
{

#if defined(DRUMTUNA_UI_DEV_SERVER_URL)
const juce::String startUrl { DRUMTUNA_UI_DEV_SERVER_URL };
#else
const juce::String& startUrl = juce::WebBrowserComponent::getResourceProviderRoot();
#endif

juce::RangedAudioParameter& parameter (DrumTunaProcessor& processor, const char* id)
{
    auto* p = processor.getParameters().getParameter (id);
    jassert (p != nullptr);
    return *p;
}

int intArgument (const juce::Array<juce::var>& args, int index)
{
    return args.size() > index ? static_cast<int> (args[index]) : 0;
}

} // namespace

bool DrumTunaEditor::Browser::pageAboutToLoad (const juce::String& newUrl)
{
    return newUrl.startsWith (startUrl) || newUrl.startsWith (getResourceProviderRoot());
}

struct DrumTunaEditor::Attachments
{
    explicit Attachments (DrumTunaEditor& e)
        : drum (parameter (e.owner, ids::drum), e.drumRelay, nullptr),
          mode (parameter (e.owner, ids::mode), e.modeRelay, nullptr),
          lugCount (parameter (e.owner, ids::lugCount), e.lugCountRelay, nullptr),
          strikesPerLug (parameter (e.owner, ids::strikesPerLug), e.strikesPerLugRelay, nullptr),
          average (parameter (e.owner, ids::average), e.averageRelay, nullptr),
          threshold (parameter (e.owner, ids::threshold), e.thresholdRelay, nullptr),
          input (parameter (e.owner, ids::input), e.inputRelay, nullptr),
          slot (parameter (e.owner, ids::slot), e.slotRelay, nullptr),
          reference (parameter (e.owner, ids::reference), e.referenceRelay, nullptr),
          scheme (parameter (e.owner, ids::scheme), e.schemeRelay, nullptr),
          snap (parameter (e.owner, ids::snap), e.snapRelay, nullptr),
          a4 (parameter (e.owner, ids::a4), e.a4Relay, nullptr),
          notation (parameter (e.owner, ids::notation), e.notationRelay, nullptr)
    {
    }

    juce::WebComboBoxParameterAttachment drum;
    juce::WebComboBoxParameterAttachment mode;
    juce::WebSliderParameterAttachment lugCount;
    juce::WebSliderParameterAttachment strikesPerLug;
    juce::WebSliderParameterAttachment average;
    juce::WebSliderParameterAttachment threshold;
    juce::WebComboBoxParameterAttachment input;
    juce::WebComboBoxParameterAttachment slot;
    juce::WebComboBoxParameterAttachment reference;
    juce::WebComboBoxParameterAttachment scheme;
    juce::WebToggleButtonParameterAttachment snap;
    juce::WebSliderParameterAttachment a4;
    juce::WebComboBoxParameterAttachment notation;
};

DrumTunaEditor::DrumTunaEditor (DrumTunaProcessor& p)
    : AudioProcessorEditor (&p),
      owner (p),
      browser (makeOptions())
{
    addAndMakeVisible (browser);
    browser.goToURL (startUrl);

    setResizable (true, true);
    setResizeLimits (640, 420, 1920, 1200);
    setSize (defaultWidth, defaultHeight);
    startTimerHz (30);
}

DrumTunaEditor::~DrumTunaEditor()
{
    stopTimer();
    attachments = nullptr;
}

juce::WebBrowserComponent::Options DrumTunaEditor::makeOptions()
{
    auto complete = [] (juce::WebBrowserComponent::NativeFunctionCompletion& done) { done (juce::var()); };

    return juce::WebBrowserComponent::Options {}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (
            juce::File::getSpecialLocation (juce::File::SpecialLocationType::tempDirectory)))
        .withNativeIntegrationEnabled()
        .withOptionsFrom (drumRelay)
        .withOptionsFrom (modeRelay)
        .withOptionsFrom (lugCountRelay)
        .withOptionsFrom (strikesPerLugRelay)
        .withOptionsFrom (averageRelay)
        .withOptionsFrom (thresholdRelay)
        .withOptionsFrom (inputRelay)
        .withOptionsFrom (slotRelay)
        .withOptionsFrom (referenceRelay)
        .withOptionsFrom (schemeRelay)
        .withOptionsFrom (snapRelay)
        .withOptionsFrom (a4Relay)
        .withOptionsFrom (notationRelay)
        // The page calls this once it has loaded: from then on it can receive events.
        .withNativeFunction ("getState", [this] (const juce::Array<juce::var>&, auto done) {
            pageReady = true;
            if (attachments == nullptr)
                attachments = std::make_unique<Attachments> (*this); // sends every current value
            done (currentState());
        })
        .withNativeFunction ("resetAverage", [this, complete] (const juce::Array<juce::var>&, auto done) {
            sendCommand (CommandType::ResetAverage);
            complete (done);
        })
        .withNativeFunction ("selectLug", [this, complete] (const juce::Array<juce::var>& args, auto done) {
            sendCommand (CommandType::SelectLug, intArgument (args, 0));
            complete (done);
        })
        .withNativeFunction ("resetLugs", [this, complete] (const juce::Array<juce::var>&, auto done) {
            sendCommand (CommandType::ResetLugs);
            complete (done);
        })
        .withNativeFunction ("clearSlot", [this, complete] (const juce::Array<juce::var>& args, auto done) {
            sendCommand (CommandType::ClearSlot, intArgument (args, 0));
            complete (done);
        })
        .withNativeFunction ("clearKit", [this, complete] (const juce::Array<juce::var>&, auto done) {
            sendCommand (CommandType::ClearKit);
            complete (done);
        })
        .withResourceProvider ([] (const juce::String& url) { return getWebUiResource (url); });
}

void DrumTunaEditor::sendCommand (CommandType type, int index)
{
    Command command;
    command.type = type;
    command.index = index;
    owner.getWorker().send (command);
}

juce::var DrumTunaEditor::currentState()
{
    owner.getWorker().readSnapshot (snapshot);
    const auto a4Hz = static_cast<double> (owner.getParameters().getRawParameterValue (ids::a4)->load());
    return makeStateMessage (snapshot, a4Hz, owner.getWorker().droppedSamples());
}

void DrumTunaEditor::timerCallback()
{
    if (pageReady)
        browser.emitEventIfBrowserIsVisible ("state", currentState());
}

void DrumTunaEditor::paint (juce::Graphics& g)
{
    // Shown for the moment the page takes to load: the interface background.
    g.fillAll (juce::Colour (0xff0d0f12));
}

void DrumTunaEditor::resized()
{
    browser.setBounds (getLocalBounds());
}

} // namespace drumtuna::plugin
