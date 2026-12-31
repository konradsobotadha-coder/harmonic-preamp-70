cmake_minimum_required(VERSION 3.22)
project(HarmonicPreamp70 VERSION 0.5.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(EMBER_BUILD_PLUGIN "Build the JUCE plug-in" ON)
option(EMBER_BUILD_TESTS "Build dependency-free DSP tests" ON)

if(EMBER_BUILD_TESTS)
  enable_testing()
  add_executable(ember_dsp_tests tests/DspTests.cpp)
  target_include_directories(ember_dsp_tests PRIVATE Source)
  add_test(NAME ember_dsp_tests COMMAND ember_dsp_tests)
endif()

if(EMBER_BUILD_PLUGIN)
  include(FetchContent)
  set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
  # macOS distribution is Audio Unit only; Windows retains VST3.
  if(APPLE)
    set(formats AU)
  else()
    set(formats VST3 Standalone)
  endif()
  juce_add_plugin(HarmonicPreamp70
    COMPANY_NAME "Saturday Audio Solutions"
    BUNDLE_ID org.harmonicpreamp70.channelstrip
    PLUGIN_MANUFACTURER_CODE Embr
    PLUGIN_CODE Ebln
    FORMATS ${formats}
    PRODUCT_NAME "Harmonic Preamp 70"
    DESCRIPTION "Class-A inspired channel strip, EQ, optical dynamics and harmonic matrix"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)
  juce_add_binary_data(HP70Skin SOURCES
    assets/output_knob.png assets/red_knob.png assets/silver_knob.png assets/approved_panel.png
    assets/harmonics_olive_enamel.png)
  juce_generate_juce_header(HarmonicPreamp70)
  target_sources(HarmonicPreamp70 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_compile_definitions(HarmonicPreamp70 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(HarmonicPreamp70 PRIVATE juce::juce_audio_utils HP70Skin
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
  # Native editor snapshot and switch-state regression test. Built from the
  # exact same processor/editor sources, not a mockup or reimplementation.
  if(EMBER_BUILD_TESTS)
    juce_add_console_app(ember_editor_smoke PRODUCT_NAME "HP70 Editor Smoke")
    juce_generate_juce_header(ember_editor_smoke)
    target_sources(ember_editor_smoke PRIVATE tests/EditorSmoke.cpp
      Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(ember_editor_smoke PRIVATE Source)
    target_compile_definitions(ember_editor_smoke PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(ember_editor_smoke PRIVATE juce::juce_audio_utils HP70Skin
      juce::juce_recommended_config_flags)
  endif()
endif()


