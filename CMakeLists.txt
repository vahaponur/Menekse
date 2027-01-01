cmake_minimum_required(VERSION 3.22)

# Oldest macOS the plug-in runs on. It only works before project(); an empty value left in an old build folder counts as not set.
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS the plug-in runs on" FORCE)
endif()

# Windows: the C++ runtime goes into the plug-in, so that nobody has to install Microsoft's redistributable first.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The one place where the version lives. A release tag has to match it (v3.0.0).
# Builds are native; the download for macOS is made with -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64".
project(Menekse VERSION 3.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(install_default OFF)
if(APPLE)       # no enable_language(OBJCXX) here: JUCE's .mm files would lose -fvisibility=hidden and mix with other JUCE plug-ins and hosts
    set(install_default ON)
endif()
option(MENEKSE_INSTALL "Copy the finished plug-ins into the user's plug-in folders" ${install_default})
option(MENEKSE_TESTS   "Build the tests and the development tools" ON)

# JUCE is not part of this repository: a copy in libs/JUCE is used if there is one, otherwise CMake fetches it from GitHub.
set(MENEKSE_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/JUCE" CACHE PATH "A checkout of JUCE 8.0.15")
if(EXISTS "${MENEKSE_JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${MENEKSE_JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    message(STATUS "Menekse: no JUCE in ${MENEKSE_JUCE_DIR}, fetching 8.0.15 from GitHub")
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15 GIT_SHALLOW TRUE)        # commit 91ad83ae34a81e0833b1a2b0866f54846370ae53
    FetchContent_MakeAvailable(JUCE)
endif()

set(MENEKSE_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
    Source/PresetStore.cpp)

set(MENEKSE_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    MENEKSE_VERSION="${PROJECT_VERSION}")

set(formats VST3 Standalone)
if(APPLE)
    list(PREPEND formats AU)
endif()

juce_add_plugin(Menekse
    COMPANY_NAME "Asynced Labs"
    COMPANY_COPYRIGHT "Copyright (C) 2026-2027 Asynced Labs, AGPL-3.0"
    BUNDLE_ID com.asyncedlabs.menekse
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${MENEKSE_INSTALL}
    PLUGIN_MANUFACTURER_CODE Vhpl
    PLUGIN_CODE Mnks
    FORMATS ${formats}
    PRODUCT_NAME "Menekse")

juce_generate_juce_header(Menekse)
target_sources(Menekse PRIVATE ${MENEKSE_SOURCES})
target_include_directories(Menekse PRIVATE Source)
target_compile_definitions(Menekse PUBLIC ${MENEKSE_DEFS})
target_link_libraries(Menekse PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    $<$<PLATFORM_ID:Darwin>:juce::juce_recommended_lto_flags>       # clang on Windows and Linux would need extra linker parts for it
    juce::juce_recommended_warning_flags)

if(NOT MENEKSE_TESTS)
    return()
endif()

# ---- offline render test (console app): renders every preset, checks NaN/silence, writes WAV + UI PNG
juce_add_console_app(MenekseTest PRODUCT_NAME "MenekseTest")
juce_generate_juce_header(MenekseTest)
target_sources(MenekseTest PRIVATE Test/RenderTest.cpp ${MENEKSE_SOURCES})
target_include_directories(MenekseTest PRIVATE Source)
target_compile_definitions(MenekseTest PRIVATE ${MENEKSE_DEFS}
    JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Menekse" JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(MenekseTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# ---- audio-only test (no editor): fast check of the engine and every preset
juce_add_console_app(MenekseAudioTest PRODUCT_NAME "MenekseAudioTest")
juce_generate_juce_header(MenekseAudioTest)
target_sources(MenekseAudioTest PRIVATE Test/RenderTest.cpp Source/PluginProcessor.cpp Source/Presets.cpp Source/PresetStore.cpp)
target_include_directories(MenekseAudioTest PRIVATE Source)
target_compile_definitions(MenekseAudioTest PRIVATE ${MENEKSE_DEFS} MENEKSE_HEADLESS=1
    JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Menekse" JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(MenekseAudioTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# ---- dev probe (numeric checks of the voice)
juce_add_console_app(MenekseProbe PRODUCT_NAME "MenekseProbe")
juce_generate_juce_header(MenekseProbe)
target_sources(MenekseProbe PRIVATE tools/Probe.cpp)
target_include_directories(MenekseProbe PRIVATE Source)
target_compile_definitions(MenekseProbe PRIVATE ${MENEKSE_DEFS} JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(MenekseProbe PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)

# ---- freezes how v2 sounds (compiled against the engine of version 2 in Test/v2); Test/CompatTest.cpp compares against its output
juce_add_console_app(MenekseDumpV2 PRODUCT_NAME "MenekseDumpV2")
juce_generate_juce_header(MenekseDumpV2)
target_sources(MenekseDumpV2 PRIVATE tools/DumpFixtures.cpp Test/v2/PluginProcessor.cpp Test/v2/Presets.cpp)
target_include_directories(MenekseDumpV2 PRIVATE Test/v2)
target_compile_definitions(MenekseDumpV2 PRIVATE ${MENEKSE_DEFS} MENEKSE_HEADLESS=1
    JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Menekse" JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(MenekseDumpV2 PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

# ---- v2 compatibility: old project states, factory presets and the parameter table
juce_add_console_app(MenekseCompatTest PRODUCT_NAME "MenekseCompatTest")
juce_generate_juce_header(MenekseCompatTest)
target_sources(MenekseCompatTest PRIVATE Test/CompatTest.cpp Source/PluginProcessor.cpp Source/Presets.cpp Source/PresetStore.cpp)
target_include_directories(MenekseCompatTest PRIVATE Source)
target_compile_definitions(MenekseCompatTest PRIVATE ${MENEKSE_DEFS} MENEKSE_HEADLESS=1
    JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Menekse" JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(MenekseCompatTest PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

# ---- behaviour against the reference manual and published TB-303 figures, measured
juce_add_console_app(MenekseFeatureTest PRODUCT_NAME "MenekseFeatureTest")
juce_generate_juce_header(MenekseFeatureTest)
target_sources(MenekseFeatureTest PRIVATE Test/FeatureTest.cpp Source/PluginProcessor.cpp Source/Presets.cpp Source/PresetStore.cpp)
target_include_directories(MenekseFeatureTest PRIVATE Source)
target_compile_definitions(MenekseFeatureTest PRIVATE ${MENEKSE_DEFS} MENEKSE_HEADLESS=1
    JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Menekse" JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(MenekseFeatureTest PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

# ---- dev tool: picture of the rendered knobs
juce_add_console_app(MenekseKnobs PRODUCT_NAME "MenekseKnobs")
juce_generate_juce_header(MenekseKnobs)
target_sources(MenekseKnobs PRIVATE tools/KnobPreview.cpp)
target_include_directories(MenekseKnobs PRIVATE Source)
target_compile_definitions(MenekseKnobs PRIVATE ${MENEKSE_DEFS} JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(MenekseKnobs PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

# ---- presses, drags and drops on the real panel
juce_add_console_app(MenekseUiTest PRODUCT_NAME "MenekseUiTest")
juce_generate_juce_header(MenekseUiTest)
target_sources(MenekseUiTest PRIVATE Test/UiTest.cpp ${MENEKSE_SOURCES})
target_include_directories(MenekseUiTest PRIVATE Source)
target_compile_definitions(MenekseUiTest PRIVATE ${MENEKSE_DEFS}
    JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Menekse" JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(MenekseUiTest PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

# ---- the installed VST3 / AU inside a real host: preset lists clicked while a MIDI line plays (macOS only)
if(APPLE)
juce_add_console_app(MenekseHostTest PRODUCT_NAME "MenekseHostTest")
juce_generate_juce_header(MenekseHostTest)
target_sources(MenekseHostTest PRIVATE Test/HostTest.mm)
target_compile_definitions(MenekseHostTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1)
target_link_libraries(MenekseHostTest PRIVATE juce::juce_audio_utils juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags)
endif()
