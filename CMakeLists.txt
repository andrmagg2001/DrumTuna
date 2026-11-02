cmake_minimum_required(VERSION 3.22)

project(DrumTuna VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DRUMTUNA_BUILD_TESTS "Build engine tests" ON)
option(DRUMTUNA_BUILD_TOOLS "Build command line tools" ON)
option(DRUMTUNA_BUILD_PLUGIN "Build the JUCE plugin (downloads JUCE)" OFF)

# Link privately from our own targets only, so third-party code keeps its own warning settings.
add_library(drumtuna_warnings INTERFACE)
target_compile_options(drumtuna_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)

if(DRUMTUNA_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(engine)
