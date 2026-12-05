#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

#include <optional>

namespace drumtuna::plugin
{

// Serves the built web interface (ui/dist, zipped into the binary) to the WebView.
std::optional<juce::WebBrowserComponent::Resource> getWebUiResource (const juce::String& url);

} // namespace drumtuna::plugin
