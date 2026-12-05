cmake_minimum_required(VERSION 3.22)

# macOS 12 or later: its WebKit runs the web interface. Set before project() to take effect.
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")

project(DrumTuna VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DRUMTUNA_BUILD_TESTS "Build engine tests" ON)
option(DRUMTUNA_BUILD_TOOLS "Build command line tools" ON)
option(DRUMTUNA_BUILD_PLUGIN "Build the JUCE plugin (downloads JUCE)" OFF)
option(DRUMTUNA_BUILD_AAX "Also build the AAX format (Pro Tools needs it signed with PACE)" OFF)
option(DRUMTUNA_INSTALL_AFTER_BUILD "Copy the built plugins into ~/Library/Audio/Plug-Ins" ON)
option(DRUMTUNA_HARDENED_RUNTIME "Enable the hardened runtime (needed for notarization)" OFF)
option(DRUMTUNA_UI_DEV_SERVER "Load the interface from the Vite dev server (development only)" OFF)

# Link privately from our own targets only, so third-party code keeps its own warning settings.
add_library(drumtuna_warnings INTERFACE)
target_compile_options(drumtuna_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)

if(DRUMTUNA_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(engine)

if(DRUMTUNA_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(DRUMTUNA_BUILD_PLUGIN)
    include(cmake/Juce.cmake)
    add_subdirectory(plugin)
endif()
