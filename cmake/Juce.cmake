# JUCE, pinned to a release archive and its hash (no git needed, reproducible builds).
include(FetchContent)

set(DRUMTUNA_JUCE_VERSION 9.0.4)
FetchContent_Declare(juce
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/${DRUMTUNA_JUCE_VERSION}.tar.gz
    URL_HASH SHA256=e2bee25d5c776118aea550ad168a3dc9520c0669a79bd9f5a72b9f404ee1c40a
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(juce)
