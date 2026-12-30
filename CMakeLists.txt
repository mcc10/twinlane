cmake_minimum_required(VERSION 3.22)
project(Twinlane VERSION 0.508.0 LANGUAGES C CXX)
# Build the Microsoft runtime in, so the program runs without installing it separately.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Uses a local JUCE checkout if you pass -DJUCE_DIR=path, otherwise downloads it.
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

add_subdirectory(SuperCollider)
add_subdirectory(PureData)
add_subdirectory(Csound)
add_subdirectory(ChucK)
add_subdirectory(Verovio)
file(GLOB PIANO CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Piano/*.ogg)
list(LENGTH PIANO NOTES)
if(NOT NOTES EQUAL 30)
  message(FATAL_ERROR "The Piano folder should hold 30 samples, and has ${NOTES}")
endif()
file(GLOB PATCHES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/PureData/lib/*.pd ${CMAKE_CURRENT_SOURCE_DIR}/PureData/examples/*.pd ${CMAKE_CURRENT_SOURCE_DIR}/Csound/examples/*.csd ${CMAKE_CURRENT_SOURCE_DIR}/ChucK/examples/*.ck ${CMAKE_CURRENT_SOURCE_DIR}/ChucK/blocks/*.ck ${CMAKE_CURRENT_SOURCE_DIR}/Csound/blocks/*.orc ${CMAKE_CURRENT_SOURCE_DIR}/Demos/*.twinlane ${CMAKE_CURRENT_SOURCE_DIR}/Demos/pictures/*.png)
juce_add_binary_data(TwinlaneData SOURCES ${PATCHES} Csound/csound-manual.zip Csound/csound-sounds.zip PureData/pd-manual.zip ChucK/chuck-manual.zip Verovio/score-fonts.zip Languages.txt SuperCollider/twinlane.scd Blender/twinlane_blender.py Godot/twinlane.gd Processing/Twinlane/Twinlane.pde SuperCollider/TwinlaneRoute.sc SuperCollider/workstation.scd SuperCollider/library/library.zip SuperCollider/library/code.zip SuperCollider/library/plugins.zip SuperCollider/patches/scpatches.zip SuperCollider/patchbay/patchbay.zip SuperCollider/patches/tl_copy.scsyndef ${PIANO})
set_target_properties(TwinlaneData PROPERTIES POSITION_INDEPENDENT_CODE ON)

# SuperCollider's language with its classes and help, made by SuperCollider/Language.cmake.
juce_add_binary_data(TwinlaneLanguage HEADER_NAME LanguageData.h NAMESPACE LanguageData SOURCES ${LANGUAGE_ZIP})
set_target_properties(TwinlaneLanguage PROPERTIES POSITION_INDEPENDENT_CODE ON)
add_dependencies(TwinlaneLanguage twinlane_language)

# The video editor is a part of Twinlane too. Its code, and the separate programs made from it, are in Video/.
juce_add_binary_data(VideoHelp HEADER_NAME HelpData.h NAMESPACE HelpData SOURCES Video/Help/help.md)
set_target_properties(VideoHelp PROPERTIES POSITION_INDEPENDENT_CODE ON)
juce_add_binary_data(VideoHydra HEADER_NAME HydraData.h NAMESPACE HydraData SOURCES Video/Hydra/hydra.js)
set_target_properties(VideoHydra PROPERTIES POSITION_INDEPENDENT_CODE ON)
set(VIDEO Core Render Media MediaWindows MediaOther Phones Webcam Programs Help Pitch Hydra Desk Jobs Takes Obs VideoProcessor VideoEditor Timeline MixerView CodeWindow)
list(TRANSFORM VIDEO PREPEND Video/Source/)
list(TRANSFORM VIDEO APPEND .cpp)
set_source_files_properties(Video/Source/Render.cpp PROPERTIES COMPILE_OPTIONS "$<IF:$<BOOL:${MSVC}>,/fp:fast;/O2,-O3;-ffast-math>")

juce_add_plugin(Twinlane
  PRODUCT_NAME "Twinlane"
  COMPANY_NAME "Twinlane"
  PLUGIN_MANUFACTURER_CODE Twln
  PLUGIN_CODE Tln1
  FORMATS VST3 Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Sampler
  MICROPHONE_PERMISSION_ENABLED TRUE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Twinlane PRIVATE Source/RollView.cpp Source/LoopView.cpp Source/Carry.cpp Source/Eyelid.cpp Source/OpenEye.cpp Source/InstFinder.cpp Source/ClickThrough.cpp Source/InputView.cpp Source/GeneratorView.cpp Source/GuitarHand.cpp Source/Generators.cpp Source/Tracks.cpp Source/Resample.cpp Source/Engine.cpp Source/Twin.cpp Source/Commands.cpp Source/ScEffects.cpp Source/ClipEdit.cpp Source/Stack.cpp Source/Blocks.cpp Source/Patterns.cpp Source/PatternExamples.cpp Source/Roll.cpp Source/Effects.cpp Source/Looper.cpp Source/NoteFx.cpp Source/FaustFx.cpp Source/Tune.cpp Source/Limiter.cpp Source/Synth.cpp Source/SynthText.cpp Source/ProjectIO.cpp Source/WindowsMedia.cpp Source/Demos.cpp Source/PictureSound.cpp Source/Score.cpp Source/ScoreEdit.cpp Source/Engrave.cpp Source/Lfo.cpp Source/Processor.cpp Source/Editor.cpp Source/ClipView.cpp Source/CommandsView.cpp Source/Rack.cpp Source/SynthView.cpp Source/Browser.cpp Source/Code.cpp Source/CodeView.cpp Source/Scopes.cpp Source/Kits.cpp Source/AddOns.cpp Source/Font.cpp Source/Stream.cpp Source/SongClock.cpp Source/Pads.cpp Source/SongBar.cpp Source/SynthLibrary.cpp Source/UserSynths.cpp Source/Help.cpp Source/LibraryView.cpp Source/HelpView.cpp Source/Plugins.cpp Source/PluginView.cpp Source/Patch.cpp Source/PdPatch.cpp Source/PdDoc.cpp Source/CsPatch.cpp Source/ScPatch.cpp Source/Bay.cpp Source/CkPatch.cpp Source/Manual.cpp Source/PatchView.cpp Source/PdEdit.cpp Source/RecorderView.cpp Source/ScoreView.cpp Source/LfoView.cpp Source/SampleEdit.cpp Source/SampleView.cpp Source/Terminal.cpp Source/KeysView.cpp Source/KeysHelp.cpp Source/MixerView.cpp Source/LaneBar.cpp Source/GuitarView.cpp Source/MidiIn.cpp Source/PatternText.cpp Source/PatternTextView.cpp Source/MidiDrop.cpp Source/Guitar.cpp Source/ExportView.cpp)
target_sources(Twinlane PRIVATE ${VIDEO} Source/PatternPlay.cpp Source/VideoRoom.cpp Source/PhoneMic.cpp Source/Controllers.cpp Source/BayView.cpp Source/Updates.cpp Source/Bridge.cpp Source/Crash.cpp)
target_include_directories(Twinlane PRIVATE Signalsmith) # time stretching (MIT)
target_include_directories(Twinlane PRIVATE Fst) # a free description of the older VST kind, by reverse engineering (GPL)
target_compile_definitions(Twinlane PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_VST=1 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Twinlane
  PRIVATE juce::juce_audio_utils juce::juce_osc juce::juce_dsp juce::juce_cryptography TwinlaneData TwinlaneLanguage VideoHelp VideoHydra juce::juce_javascript $<$<PLATFORM_ID:Windows>:mfuuid> $<$<PLATFORM_ID:Windows>:propsys> $<$<PLATFORM_ID:Windows>:uuid> scserver twinlane_pd twinlane_csound twinlane_chuck twinlane_verovio
  PUBLIC juce::juce_recommended_config_flags $<$<BOOL:${TWINLANE_LTO}>:juce::juce_recommended_lto_flags>)
option(TWINLANE_LTO "Optimise the whole program at the end. Slow to build" ON)

if (MSVC) # which function lies where, to read a crash with
  foreach (t Twinlane_Standalone Twinlane_VST3)
    if (TARGET ${t})
      target_link_options (${t} PRIVATE /MAP)
    endif()
  endforeach()
endif()
option(TWINLANE_TESTS "Build the engine tests" OFF)
if(TWINLANE_TESTS)
  juce_add_console_app(TwinlaneTests)
  target_sources(TwinlaneTests PRIVATE Tests/EngineTests.cpp Tests/Songs.cpp Tests/CrashReport.cpp Source/GuitarHand.cpp Source/Generators.cpp Source/Tracks.cpp Source/Resample.cpp Source/SampleEdit.cpp Source/MidiIn.cpp Source/PatternText.cpp Source/Engine.cpp Source/Twin.cpp Source/Commands.cpp Source/ScEffects.cpp Source/ClipEdit.cpp Source/Stack.cpp Source/Blocks.cpp Source/Patterns.cpp Source/PatternExamples.cpp Source/Roll.cpp Source/Effects.cpp Source/Looper.cpp Source/NoteFx.cpp Source/FaustFx.cpp Source/Tune.cpp Source/Limiter.cpp Source/Synth.cpp Source/SynthText.cpp Source/ProjectIO.cpp Source/WindowsMedia.cpp Source/Demos.cpp Source/PictureSound.cpp Source/Score.cpp Source/ScoreEdit.cpp Source/Engrave.cpp Source/Lfo.cpp Source/Code.cpp Source/Kits.cpp Source/Font.cpp Source/Stream.cpp Source/SynthLibrary.cpp Source/UserSynths.cpp Source/Help.cpp Source/Patch.cpp Source/PdPatch.cpp Source/PdDoc.cpp Source/CsPatch.cpp Source/ScPatch.cpp Source/Bay.cpp Source/CkPatch.cpp Source/Manual.cpp)
  if (MSVC)
    target_compile_options (TwinlaneTests PRIVATE /Zi)
    target_link_options (TwinlaneTests PRIVATE /DEBUG)
  endif()
  target_compile_definitions(TwinlaneTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_PLUGINHOST_VST3=0)
  target_include_directories(TwinlaneTests PRIVATE Signalsmith)
  target_link_libraries(TwinlaneTests PRIVATE juce::juce_dsp juce::juce_audio_processors juce::juce_audio_formats juce::juce_audio_basics juce::juce_data_structures TwinlaneData TwinlaneLanguage scserver twinlane_pd twinlane_csound twinlane_chuck twinlane_verovio)
  # The whole program, without its window: what a controller does, from the wire to the sound.
  juce_add_console_app(TwinlaneAppTests)
  target_sources(TwinlaneAppTests PRIVATE Tests/AppTests.cpp Tests/MakeGames.cpp Tests/VideoInside.cpp Tests/CrashReport.cpp)
  if (MSVC)
    target_compile_options (TwinlaneAppTests PRIVATE /Zi)
    target_link_options (TwinlaneAppTests PRIVATE /DEBUG)
  endif()
  target_include_directories(TwinlaneAppTests PRIVATE $<TARGET_PROPERTY:Twinlane,INCLUDE_DIRECTORIES>)
  target_compile_definitions(TwinlaneAppTests PRIVATE $<TARGET_PROPERTY:Twinlane,COMPILE_DEFINITIONS>)
  add_library(TwinlaneOldPlug MODULE Tests/OldPlug.cpp)
  target_include_directories(TwinlaneOldPlug PRIVATE Fst)
  set_target_properties(TwinlaneOldPlug PROPERTIES PREFIX "" CXX_STANDARD 20)
  add_dependencies(TwinlaneAppTests TwinlaneOldPlug)
  target_compile_definitions(TwinlaneAppTests PRIVATE OLD_PLUG="$<TARGET_FILE:TwinlaneOldPlug>")
  target_link_libraries(TwinlaneAppTests PRIVATE Twinlane TwinlaneData TwinlaneLanguage VideoHelp VideoHydra scserver twinlane_pd twinlane_csound twinlane_chuck twinlane_verovio)
endif()
if (TRY_CSOUND)
  add_executable (cstest Csound/try/cstest.cpp)
  target_link_libraries (cstest PRIVATE twinlane_csound)
  target_include_directories (cstest PRIVATE ${CMAKE_BINARY_DIR}/_deps/csound-src/include)
  if (MSVC)
    target_compile_options (twinlane_csound PRIVATE /Zi)
    target_link_options (cstest PRIVATE /DEBUG)
  endif()
endif()
