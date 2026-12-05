# Web interface: built with npm (Vite) and zipped into the plugin binary.
find_program(DRUMTUNA_NPM npm REQUIRED)
set(DRUMTUNA_UI_DIR ${PROJECT_SOURCE_DIR}/ui)
set(DRUMTUNA_UI_ZIP ${CMAKE_CURRENT_BINARY_DIR}/webui.zip)
file(GLOB_RECURSE DRUMTUNA_UI_SOURCES CONFIGURE_DEPENDS ${DRUMTUNA_UI_DIR}/src/* ${DRUMTUNA_UI_DIR}/public/*)
list(APPEND DRUMTUNA_UI_SOURCES
    ${DRUMTUNA_UI_DIR}/index.html
    ${DRUMTUNA_UI_DIR}/package.json
    ${DRUMTUNA_UI_DIR}/package-lock.json
    ${DRUMTUNA_UI_DIR}/tsconfig.json
    ${DRUMTUNA_UI_DIR}/vite.config.ts)

add_custom_command(
    OUTPUT ${DRUMTUNA_UI_ZIP}
    COMMAND ${DRUMTUNA_NPM} ci --no-audit --no-fund --loglevel=error
    COMMAND ${DRUMTUNA_NPM} run build
    COMMAND ${CMAKE_COMMAND} -E rm -f ${DRUMTUNA_UI_ZIP}
    COMMAND ${CMAKE_COMMAND} -E chdir ${DRUMTUNA_UI_DIR}/dist ${CMAKE_COMMAND} -E tar cf ${DRUMTUNA_UI_ZIP} --format=zip .
    WORKING_DIRECTORY ${DRUMTUNA_UI_DIR}
    DEPENDS ${DRUMTUNA_UI_SOURCES}
    COMMENT "Building the web interface"
    VERBATIM)

juce_add_binary_data(DrumTunaWebUi HEADER_NAME DrumTunaWebUi.h NAMESPACE DrumTunaWebUi SOURCES ${DRUMTUNA_UI_ZIP})

set(DRUMTUNA_PLUGIN_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/AnalysisWorker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/Parameters.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/PluginEditor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/PluginProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/StateMessage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/WebUi.cpp)
# Strict warnings on our sources only, not on the JUCE modules compiled into the same targets.
set_source_files_properties(${DRUMTUNA_PLUGIN_SOURCES} PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wshadow;-Wconversion")

set(DRUMTUNA_FORMATS VST3 AU Standalone)
if(DRUMTUNA_BUILD_AAX)
    list(APPEND DRUMTUNA_FORMATS AAX)
endif()

# PLUGIN_MANUFACTURER_CODE and PLUGIN_CODE identify the plugin in saved DAW projects: never change
# them after a public release.
juce_add_plugin(DrumTuna
    PRODUCT_NAME "DrumTuna"
    COMPANY_NAME "DrumTuna"
    COMPANY_WEBSITE "https://github.com/andrmagg2001/DrumTuna"
    COMPANY_COPYRIGHT "Free software under the GNU AGPL v3 or later"
    BUNDLE_ID "com.drumtuna.drumtuna"
    PLUGIN_MANUFACTURER_CODE Dtna
    PLUGIN_CODE Dtun
    FORMATS ${DRUMTUNA_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Analyzer Tools
    AU_MAIN_TYPE kAudioUnitType_Effect
    AAX_CATEGORY None
    COPY_PLUGIN_AFTER_BUILD ${DRUMTUNA_INSTALL_AFTER_BUILD}
    AAX_COPY_DIR ${CMAKE_BINARY_DIR}/aax
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "DrumTuna listens to your drum through the audio input to measure its pitch."
    HARDENED_RUNTIME_ENABLED ${DRUMTUNA_HARDENED_RUNTIME}
    HARDENED_RUNTIME_OPTIONS com.apple.security.device.audio-input
    ICON_BIG ${PROJECT_SOURCE_DIR}/packaging/icon/icon-1024.png)

target_sources(DrumTuna PRIVATE ${DRUMTUNA_PLUGIN_SOURCES})
target_include_directories(DrumTuna PRIVATE Source)

set(DRUMTUNA_PLUGIN_DEFINITIONS JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(DRUMTUNA_UI_DEV_SERVER)
    list(APPEND DRUMTUNA_PLUGIN_DEFINITIONS DRUMTUNA_UI_DEV_SERVER_URL="http://localhost:5173/")
endif()
target_compile_definitions(DrumTuna PUBLIC ${DRUMTUNA_PLUGIN_DEFINITIONS})

target_link_libraries(DrumTuna
    PRIVATE
        DrumTunaWebUi
        drumtuna::engine
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(DRUMTUNA_BUILD_TESTS)
    # The processor and editor sources again, in a console app that drives them like a host would.
    juce_add_console_app(DrumTunaPluginTests PRODUCT_NAME "DrumTuna Plugin Tests")
    target_sources(DrumTunaPluginTests PRIVATE tests/PluginTests.cpp ${DRUMTUNA_PLUGIN_SOURCES})
    target_include_directories(DrumTunaPluginTests PRIVATE Source ${PROJECT_SOURCE_DIR}/engine/tests)
    target_compile_definitions(DrumTunaPluginTests PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0)
    target_link_libraries(DrumTunaPluginTests
        PRIVATE
            DrumTunaWebUi
            drumtuna::engine
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME plugin COMMAND DrumTunaPluginTests)

    # Opens the real editor in a window: run it by hand (it needs a display), not from ctest.
    juce_add_gui_app(DrumTunaEditorCheck PRODUCT_NAME "DrumTuna Editor Check")
    target_sources(DrumTunaEditorCheck PRIVATE tests/EditorCheck.cpp ${DRUMTUNA_PLUGIN_SOURCES})
    target_include_directories(DrumTunaEditorCheck PRIVATE Source ${PROJECT_SOURCE_DIR}/engine/tests)
    target_compile_definitions(DrumTunaEditorCheck PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 DRUMTUNA_EDITOR_CHECK=1)
    target_link_libraries(DrumTunaEditorCheck
        PRIVATE
            DrumTunaWebUi
            drumtuna::engine
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
