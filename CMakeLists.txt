cmake_minimum_required(VERSION 3.22)
project(SuperParasitesLayersPlugin VERSION 0.6.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  # The GitHub workflow passes -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" for a universal build.
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()

option(SP_BUILD_PLUGIN "Build the AU/VST3 plugin (needs JUCE)" ON)
option(SP_BUILD_CHECK  "Build DuplicatusCheck, the host-less test of the plugin layer and panel (needs JUCE)" OFF)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# The panel's fonts (built into the plugin so it looks and measures the same on every Mac and in the check).
juce_add_binary_data(DuplicatusFonts
  HEADER_NAME AnmFontData.h
  NAMESPACE   AnmFontData
  SOURCES
    fonts/SpaceGrotesk-Regular.ttf
    fonts/SpaceGrotesk-Medium.ttf
    fonts/Marcellus-Regular.ttf)

if(SP_BUILD_PLUGIN)
# The codes below (PLUGIN_MANUFACTURER_CODE, PLUGIN_CODE) and the target name must never change: Logic finds saved
# projects' plugins by them. Only the name shown (PRODUCT_NAME) changed in 0.6.0, from "Unofficial SuperParasites Layers" to "Duplicatus".
# Plugin formats: AU + VST3 (+ Standalone for quick testing).
set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(SuperParasitesLayers
  COMPANY_NAME "particledots"
  PLUGIN_MANUFACTURER_CODE Ptdt
  PLUGIN_CODE SPLy
  FORMATS ${FORMATS}
  PRODUCT_NAME "Duplicatus"
  PLUGIN_NAME "Duplicatus"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  AU_MAIN_TYPE kAudioUnitType_MusicEffect   # lets Logic route MIDI to it as a "MIDI-controlled effect"
  COPY_PLUGIN_AFTER_BUILD TRUE)

endif()

# --- DSP core: vendored SuperParasites/stmlib code + our JUCE-free wrapper, built with plain flags ---
add_library(superparasites_core STATIC
  src/SuperParasitesEngine.cpp
  src/LayerAudio.cpp
  src/LayerLibrary.cpp
  third_party/supercell/dsp/correlator.cc
  third_party/supercell/dsp/granular_processor.cc
  third_party/supercell/dsp/kammerl_player.cc
  third_party/supercell/dsp/mu_law.cc
  third_party/supercell/dsp/pvoc/frame_transformation.cc
  third_party/supercell/dsp/pvoc/phase_vocoder.cc
  third_party/supercell/dsp/pvoc/spectral_clouds_transformation.cc
  third_party/supercell/dsp/pvoc/stft.cc
  third_party/supercell/resources.cc
  third_party/stmlib/utils/random.cc
  third_party/stmlib/dsp/units.cc
  third_party/stmlib/dsp/atan.cc)
target_include_directories(superparasites_core PUBLIC src third_party)
target_compile_definitions(superparasites_core PRIVATE TEST=1)
set_target_properties(superparasites_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
# Some upstream headers rely on <cstdio>/<cstdlib>/<cmath> being pulled in transitively.
if(MSVC)
  target_compile_options(superparasites_core PRIVATE /FIcstdio /FIcstdlib /FIcmath /FIcstring)
else()
  target_compile_options(superparasites_core PRIVATE "SHELL:-include cstdio" "SHELL:-include cstdlib" "SHELL:-include cmath" "SHELL:-include cstring" -Wno-unused-local-typedef -Wno-narrowing)
endif()

if(SP_BUILD_PLUGIN)
# --- The plugin ---
target_sources(SuperParasitesLayers PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp src/Controls.cpp)
target_compile_definitions(SuperParasitesLayers PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(SuperParasitesLayers PRIVATE
  superparasites_core
  DuplicatusFonts
  juce::juce_audio_utils
  juce::juce_recommended_config_flags
  juce::juce_recommended_warning_flags)
endif()

# --- Headless test of the DSP wrapper:  cmake --build build --target engine_test && build/engine_test ---
add_executable(engine_test EXCLUDE_FROM_ALL src/engine_test.cpp)
target_link_libraries(engine_test PRIVATE superparasites_core)

# --- Pitch Snap tests (function, knob sweep, engine pitch, all modes):  cmake --build build --target pitch_snap_test && build/pitch_snap_test ---
add_executable(pitch_snap_test EXCLUDE_FROM_ALL tests/pitch_snap_test.cpp)
target_link_libraries(pitch_snap_test PRIVATE superparasites_core)

# --- Waveform display tests (mapping, placement, Freeze, layers, hidden modes, bit-exact with display on/off, marker vs sound):
#     cmake --build build --target waveform_test && build/waveform_test ---
add_executable(waveform_test EXCLUDE_FROM_ALL tests/waveform_test.cpp)
target_link_libraries(waveform_test PRIVATE superparasites_core)
find_package(Threads)
if(Threads_FOUND)
  target_link_libraries(waveform_test PRIVATE Threads::Threads)
endif()

# --- Comparison of the 32 kHz and 48 kHz engines:  cmake --build build --target rate_compare_test && build/rate_compare_test ---
add_executable(rate_compare_test EXCLUDE_FROM_ALL tests/rate_compare_test.cpp)
target_link_libraries(rate_compare_test PRIVATE superparasites_core)

# --- Checksums of Live's output, to compare with the HD plug-in's (see the workflow) ---
add_executable(live_dump EXCLUDE_FROM_ALL tests/live_dump.cpp)
target_link_libraries(live_dump PRIVATE superparasites_core)

# --- Tests of the layers:  cmake --build build --target layers_test && build/layers_test ---
add_executable(layers_test EXCLUDE_FROM_ALL tests/layers_test.cpp)
target_link_libraries(layers_test PRIVATE superparasites_core)

# --- Tests of the layer files (saving, presets, moved files, format changes): cmake --build build --target library_test && build/library_test ---
add_executable(library_test EXCLUDE_FROM_ALL tests/library_test.cpp)
target_link_libraries(library_test PRIVATE superparasites_core)

# --- Level tests of the output stage (Output Level + soft limiter) ---
#   cmake --build build --target level_test && build/level_test            (stage and engine, no JUCE)
#   cmake --build build --target proc_level_test && build/proc_level_test  (the real plug-in processor class, headless)
add_executable(level_test EXCLUDE_FROM_ALL tests/level_test.cpp)
target_link_libraries(level_test PRIVATE superparasites_core)

add_executable(proc_level_test EXCLUDE_FROM_ALL tests/proc_level_test.cpp src/PluginProcessor.cpp src/PluginEditor.cpp src/Controls.cpp)
target_compile_definitions(proc_level_test PRIVATE JucePlugin_Name="Duplicatus" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(proc_level_test PRIVATE
  superparasites_core
  DuplicatusFonts
  juce::juce_gui_basics
  juce::juce_audio_processors
  juce::juce_recommended_config_flags)

# --- DuplicatusCheck: the plugin layer and the panel without a host (controls, saved projects, the panel and its pictures,
#     drawing cost). Not part of the plugin; the build workflow runs it on every push. ---
if(SP_BUILD_CHECK)
juce_add_console_app(DuplicatusCheck PRODUCT_NAME "DuplicatusCheck")
set_target_properties(DuplicatusCheck PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(DuplicatusCheck PRIVATE
  check/Check.cpp
  src/PluginProcessor.cpp
  src/PluginEditor.cpp
  src/Controls.cpp)
target_include_directories(DuplicatusCheck PRIVATE src)
target_compile_definitions(DuplicatusCheck PRIVATE
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_MODAL_LOOPS_PERMITTED=0
  DUP_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/check/golden"
  JucePlugin_Name="Duplicatus")
target_link_libraries(DuplicatusCheck
  PRIVATE
    superparasites_core
    DuplicatusFonts
    juce::juce_audio_processors
    juce::juce_gui_basics
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
endif()
