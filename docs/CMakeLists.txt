cmake_minimum_required(VERSION 3.22)

project(KineticFlux VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
  juce
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.12
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(juce)

juce_add_plugin(
  KineticFlux
  COMPANY_NAME "Rhizomatiks"
  PRODUCT_NAME "KINETIC FLUX"
  PLUGIN_MANUFACTURER_CODE Rhiz
  PLUGIN_CODE KFlx
  FORMATS AU VST3 Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(KineticFlux)

target_sources(
  KineticFlux
  PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/Granular/GranularEngine.cpp
    Source/Granular/GranularEngine.h
    Source/Physics/PhysicsEngine.cpp
    Source/Physics/PhysicsEngine.h
    Source/Sequencer/StepSequencer.cpp
    Source/Sequencer/StepSequencer.h
)

target_include_directories(KineticFlux PRIVATE Source)

target_compile_definitions(
  KineticFlux
  PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(
  KineticFlux
  PRIVATE
    juce::juce_audio_devices
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_osc
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
