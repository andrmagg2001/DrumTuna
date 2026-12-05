#include "WebUi.h"

#include "DrumTunaWebUi.h"

#include <mutex>
#include <unordered_map>

namespace drumtuna::plugin
{

namespace
{

juce::ZipFile& webUiArchive()
{
    static juce::MemoryInputStream stream { DrumTunaWebUi::webui_zip, static_cast<size_t> (DrumTunaWebUi::webui_zipSize), false };
    static juce::ZipFile archive { stream };
    return archive;
}

juce::String mimeTypeFor (const juce::String& path)
{
    static const std::unordered_map<juce::String, juce::String> types {
        { "html", "text/html" },  { "js", "text/javascript" }, { "css", "text/css" },
        { "svg", "image/svg+xml" }, { "png", "image/png" },     { "json", "application/json" },
        { "woff2", "font/woff2" }, { "woff", "font/woff" },     { "ico", "image/vnd.microsoft.icon" },
        { "map", "application/json" },
    };
    const auto extension = path.fromLastOccurrenceOf (".", false, false).toLowerCase();
    if (const auto found = types.find (extension); found != types.end())
        return found->second;
    return "application/octet-stream";
}

} // namespace

std::optional<juce::WebBrowserComponent::Resource> getWebUiResource (const juce::String& url)
{
    const auto path = url == "/" ? juce::String ("index.html") : url.fromFirstOccurrenceOf ("/", false, false).upToFirstOccurrenceOf ("?", false, false);

    // A single archive shared by every instance; ZipFile reads are not thread safe on their own.
    static std::mutex mutex;
    const std::lock_guard lock { mutex };

    auto& archive = webUiArchive();
    const auto* entry = archive.getEntry (path);
    if (entry == nullptr)
        return std::nullopt;

    const std::unique_ptr<juce::InputStream> stream { archive.createStreamForEntry (*entry) };
    if (stream == nullptr)
        return std::nullopt;

    juce::MemoryBlock block;
    stream->readIntoMemoryBlock (block);
    const auto* bytes = static_cast<const std::byte*> (block.getData());
    return juce::WebBrowserComponent::Resource { std::vector<std::byte> (bytes, bytes + block.getSize()), mimeTypeFor (path) };
}

} // namespace drumtuna::plugin
