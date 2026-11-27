cmake_minimum_required(VERSION 3.22)
project(UnofficialAudrey VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  # CI passes -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" for the universal build.
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()

# Turn OFF to build only the headless engine test (no JUCE download).
option(AUDREY_BUILD_PLUGIN "Build the JUCE plugin" ON)

# --- DSP core: the Audrey engine + vendored DaisySP subset, no JUCE ---
add_library(audrey_core STATIC
  src/engine/FeedbackSynthEngine.cpp
  src/engine/KarplusString.cpp
  src/engine/BiquadFilters.cpp
  src/engine/DCBlock.cpp
  src/control/AudreyController.cpp
  third_party/daisysp/limiter.cpp
  third_party/daisysp/crossfade.cpp
  third_party/daisysp/overdrive.cpp
  third_party/daisysp/oscillator.cpp
  third_party/daisysp-lgpl/reverbsc.cpp
  third_party/daisysp-lgpl/tone.cpp)
target_include_directories(audrey_core PUBLIC src/engine src/control)
# tone.cpp (LGPL folder) includes "dsp.h" from the MIT folder
target_include_directories(audrey_core PRIVATE third_party/daisysp)
set_target_properties(audrey_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --- Headless test:  cmake --build build --target engine_test && build/engine_test ---
add_executable(engine_test EXCLUDE_FROM_ALL test/engine_test.cpp)
target_link_libraries(engine_test PRIVATE audrey_core)

# Offline pitch measurement tool (renders one note to a raw float file)
add_executable(pitch_check EXCLUDE_FROM_ALL tools/pitch_check.cpp)
target_link_libraries(pitch_check PRIVATE audrey_core)
add_executable(tune_check EXCLUDE_FROM_ALL tools/tune_check.cpp)
target_link_libraries(tune_check PRIVATE audrey_core)

if(AUDREY_BUILD_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)

  # Plugin formats: AU + VST3 (+ Standalone for quick testing).
  set(FORMATS VST3 Standalone)
  if(APPLE)
    list(APPEND FORMATS AU)
  endif()

  # The panel's fonts (SIL Open Font License, see third_party/fonts), built into the plugin.
  juce_add_binary_data(SeyFonts
    HEADER_NAME SeyFontData.h
    NAMESPACE   SeyFontData
    SOURCES
      third_party/fonts/SpaceGrotesk-Regular.ttf
      third_party/fonts/SpaceGrotesk-Medium.ttf
      third_party/fonts/Marcellus-Regular.ttf)
  set_target_properties(SeyFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

  set(EDITOR_SOURCES src/PluginProcessor.cpp src/PluginEditor.cpp src/PanelControls.cpp)

  # Plugin-level test (parameters, state save/restore, CC -> host parameter). Run by CI.
  juce_add_console_app(AudreyStateTest PRODUCT_NAME "AudreyStateTest")
  set_target_properties(AudreyStateTest PROPERTIES EXCLUDE_FROM_ALL TRUE)
  target_sources(AudreyStateTest PRIVATE test/state_test.cpp ${EDITOR_SOURCES})
  target_include_directories(AudreyStateTest PRIVATE src)
  target_compile_definitions(AudreyStateTest PRIVATE
    JucePlugin_Name="Seymour" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(AudreyStateTest PRIVATE
    audrey_core SeyFonts juce::juce_audio_utils juce::juce_recommended_config_flags)

  # Panel check (opens the panel without a host: controls, title and text fit, window size, drawing cost,
  # pictures with --pictures <folder>). Run by CI.
  juce_add_console_app(SeymourPanelCheck PRODUCT_NAME "SeymourPanelCheck")
  set_target_properties(SeymourPanelCheck PROPERTIES EXCLUDE_FROM_ALL TRUE)
  target_sources(SeymourPanelCheck PRIVATE test/panel_check.cpp ${EDITOR_SOURCES})
  target_include_directories(SeymourPanelCheck PRIVATE src)
  target_compile_definitions(SeymourPanelCheck PRIVATE
    JucePlugin_Name="Seymour" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_ALSA=0 JUCE_JACK=0)
  target_link_libraries(SeymourPanelCheck PRIVATE
    audrey_core SeyFonts juce::juce_audio_processors juce::juce_gui_basics juce::juce_recommended_config_flags)

  # The CMake target keeps its old name (UnofficialAudrey) so the bundle ID stays the same; the plugin is called
  # "Seymour" from 0.2.0. Plugin and manufacturer codes never change (Logic finds saved projects' plugins by them).
  juce_add_plugin(UnofficialAudrey
    COMPANY_NAME "particledots"
    PLUGIN_MANUFACTURER_CODE Ptdt
    PLUGIN_CODE Audr
    FORMATS ${FORMATS}
    PRODUCT_NAME "Seymour"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicEffect   # Logic offers it as a "MIDI-controlled effect"
    COPY_PLUGIN_AFTER_BUILD TRUE)

  target_sources(UnofficialAudrey PRIVATE ${EDITOR_SOURCES})
  target_compile_definitions(UnofficialAudrey PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(UnofficialAudrey PRIVATE
    audrey_core
    SeyFonts
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
endif()
