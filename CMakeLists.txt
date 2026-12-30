cmake_minimum_required(VERSION 3.22)
project(Effects VERSION 0.8.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8 /bigobj)
endif()
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -uudelleenjakelua ei tarvita
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(FX_BUILD_TESTS "Build algorithm test (no JUCE)" OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# yhteinen kirjasto (git submodule)
set(KIRJASTO ${CMAKE_CURRENT_SOURCE_DIR}/lib/kirjasto/include)
if(NOT EXISTS ${KIRJASTO}/Delays.h)
    message(FATAL_ERROR "Kirjasto puuttuu: aja  git submodule update --init")
endif()

# fx_plugin(<nimi> <koodi> <hakemisto>): yhteinen runko, algoritmit hakemistosta Source/<hakemisto>
function(fx_plugin NAME CODE DIR)
    set(categories Fx ${ARGN})
    if(ARGC EQUAL 3)
        set(categories Fx Reverb Delay)
    endif()
    juce_add_plugin(${NAME}
        COMPANY_NAME "s2000591"
        PRODUCT_NAME "${NAME}"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        PLUGIN_MANUFACTURER_CODE S2k5
        PLUGIN_CODE ${CODE}
        VST3_CATEGORIES ${categories}
        FORMATS VST3)
    target_sources(${NAME} PRIVATE
        Source/${DIR}/Plugin.cpp
        Source/Common/FxProcessor.cpp
        Source/Common/FxEditor.cpp)
    target_include_directories(${NAME} PRIVATE ${KIRJASTO})
    target_compile_definitions(${NAME} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${NAME}
        PRIVATE juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endfunction()

fx_plugin(Kaiku Kai1 Kaiku)
fx_plugin(Viive Vii1 Viive)
fx_plugin(Sadekone Sad1 Sadekone)

fx_plugin(Takaisku Tks1 Takaisku Filter)
fx_plugin(Vari Var1 Vari Distortion)
# Ei nimeä Liike eikä koodia Lii1: ne ovat newstuffin Liike-pluginilla (sama VST3-tunniste)
fx_plugin(Keinu Kei1 Keinu Modulation)
fx_plugin(Oudot Oud1 Oudot Other)

if(FX_BUILD_TESTS)
    add_executable(AlgoTest tests/AlgoTest.cpp)
    target_include_directories(AlgoTest PRIVATE ${KIRJASTO})
endif()

# käyttöliittymän kuvakaappaukset (kehitysapu, ei Windows-buildissa)
option(FX_BUILD_SNAPSHOT "Build UI snapshot tool" OFF)
if(FX_BUILD_SNAPSHOT)
    juce_add_console_app(Snapshot PRODUCT_NAME "Snapshot")
    target_sources(Snapshot PRIVATE tools/Snapshot.cpp Source/Common/FxProcessor.cpp Source/Common/FxEditor.cpp)
    target_include_directories(Snapshot PRIVATE ${KIRJASTO})
    target_compile_definitions(Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_VersionString="dev")
    target_link_libraries(Snapshot PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()

juce_add_plugin(Hiukkanen
    COMPANY_NAME "s2000591" PRODUCT_NAME "Hiukkanen"
    PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE Hiu1
    IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE FORMATS VST3
    VST3_CATEGORIES Fx Delay)
target_sources(Hiukkanen PRIVATE Source/Hiukkanen/Plugin.cpp)
target_compile_definitions(Hiukkanen PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Hiukkanen PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
if(FX_BUILD_TESTS)
    add_executable(HiukkanenTest tests/HiukkanenTest.cpp)
    enable_testing()
    add_test(NAME HiukkanenDSP COMMAND HiukkanenTest)
    juce_add_console_app(HiukkanenEditorTest PRODUCT_NAME "HiukkanenEditorTest")
    target_sources(HiukkanenEditorTest PRIVATE tests/HiukkanenEditorTest.cpp)
    target_compile_definitions(HiukkanenEditorTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(HiukkanenEditorTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
    add_test(NAME HiukkanenUI COMMAND HiukkanenEditorTest)
endif()
juce_add_plugin(Puristin
    COMPANY_NAME "s2000591" PRODUCT_NAME "Puristin"
    PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE Pur7
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE FORMATS VST3
    VST3_CATEGORIES Fx Dynamics)
target_sources(Puristin PRIVATE Source/Puristin/Plugin.cpp)
target_compile_definitions(Puristin PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Puristin PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
if(FX_BUILD_TESTS)
    add_executable(PuristinTest tests/PuristinTest.cpp)
    enable_testing()
    add_test(NAME PuristinDSP COMMAND PuristinTest)
endif()

function(mixing_fx name code category source kind)
    juce_add_plugin(${name}
        COMPANY_NAME "s2000591" PRODUCT_NAME "${name}"
        PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE ${code}
        IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE FORMATS VST3
        VST3_CATEGORIES Fx ${category})
    target_sources(${name} PRIVATE Source/${source}/Plugin.cpp)
    target_compile_definitions(${name} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 PRIVATE MIX_KIND=${kind})
    target_link_libraries(${name} PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endfunction()
mixing_fx(Spektriprassi Spx8 Dynamics Spektrip 0)
mixing_fx(Punnus Pun8 Dynamics Mix 0)
mixing_fx(Vaakataso Vaa8 Spatial Mix 1)
mixing_fx(Katto Kto8 Dynamics Mix 2)
if(FX_BUILD_TESTS)
    foreach(test SpectrumTest MixTest)
        add_executable(${test} tests/${test}.cpp)
        add_test(NAME ${test} COMMAND ${test})
    endforeach()
endif()
