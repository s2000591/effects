cmake_minimum_required(VERSION 3.22)
project(Effects VERSION 0.9.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8 /bigobj)
endif()
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -uudelleenjakelua ei tarvita
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(FX_BUILD_TESTS "Build plugin and DSP tests" OFF)
option(FX_LEGACY_ONLY "Only the five retired plugins, use a separate build directory" OFF)
option(FX_DSP_ONLY "Test the processors without JUCE" OFF)
if(FX_BUILD_TESTS OR FX_DSP_ONLY)
    enable_testing()
endif()

# yhteinen kirjasto (git submodule)
set(KIRJASTO ${CMAKE_CURRENT_SOURCE_DIR}/lib/kirjasto/include)
if(NOT EXISTS ${KIRJASTO}/Delays.h)
    message(FATAL_ERROR "Kirjasto puuttuu: aja  git submodule update --init")
endif()

if(NOT FX_LEGACY_ONLY)
    add_library(StudioDSP STATIC Source/Studio/Collection.cpp)
    target_include_directories(StudioDSP PUBLIC ${KIRJASTO})
    set_target_properties(StudioDSP PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(FX_BUILD_TESTS OR FX_DSP_ONLY)
        foreach(test AlgoTest LegacyTest StudioTest HiukkanenTest PuristinTest SpectrumTest MixTest)
            add_executable(${test} tests/${test}.cpp)
            target_include_directories(${test} PRIVATE ${KIRJASTO})
            add_test(NAME ${test} COMMAND ${test})
        endforeach()
        target_link_libraries(StudioTest PRIVATE StudioDSP)
    endif()
endif()
if(FX_DSP_ONLY)
    return()
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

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

function(insert_fx name code category dir)
    juce_add_plugin(${name}
        COMPANY_NAME "s2000591" PRODUCT_NAME "${name}"
        PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE ${code}
        IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE FORMATS VST3
        VST3_CATEGORIES Fx ${category})
    target_sources(${name} PRIVATE Source/${dir}/Plugin.cpp Source/Fx/FxProcessor.cpp Source/Fx/FxEditor.cpp)
    target_include_directories(${name} PRIVATE ${KIRJASTO})
    target_compile_definitions(${name} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${name} PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
    if(NOT FX_LEGACY_ONLY)
        target_link_libraries(${name} PRIVATE StudioDSP)
    endif()
endfunction()

if(FX_LEGACY_ONLY)
    fx_plugin(Vari Var1 Vari Distortion)
    fx_plugin(Keinu Kei1 Keinu Modulation)
    fx_plugin(Oudot Oud1 Oudot Other)
    insert_fx(Liike Lii1 Modulation Liike)
    insert_fx(Outo Out1 Other Outo)
    return()
endif()

fx_plugin(Kaiku Kai1 Kaiku Reverb)
fx_plugin(Viive Vii1 Viive Delay)
fx_plugin(Sadekone Sad1 Sadekone Delay)
fx_plugin(Takaisku Tks1 Takaisku Filter)

insert_fx(Isku Isk9 Dynamics Studio)
insert_fx(Vari Var9 Distortion Studio)
insert_fx(Saro Sar9 Distortion Studio)
insert_fx(Muotoilija Muo9 Distortion Studio)
insert_fx(Keinu Kei9 Modulation Studio)
insert_fx(Liike Lii9 Modulation Studio)
insert_fx(Avaruus Ava9 Spatial Studio)
insert_fx(Suodin Suo9 Filter Studio)
insert_fx(Tulivuori Tul9 Filter Studio)
insert_fx(Silmukka Sil9 Delay Studio)
insert_fx(Kudos Kud9 Other Studio)
insert_fx(Hairio Hai9 Other Studio)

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
target_include_directories(Punnus PRIVATE ${KIRJASTO})

# The only package manifest. Each group can be built in a separate CI job.
function(package_group group)
    foreach(name IN LISTS ARGN)
        if(NOT TARGET ${name}_VST3 OR name IN_LIST packaged)
            message(FATAL_ERROR "Unrecognised or repeated plugin ${name}")
        endif()
        list(APPEND packaged ${name})
        add_dependencies(${group} ${name}_VST3)
        file(APPEND "${CMAKE_BINARY_DIR}/${group}.txt" "${name}\n")
    endforeach()
    set(packaged "${packaged}" PARENT_SCOPE)
endfunction()
set(packaged "")
foreach(group Space Mix Colour Motion)
    add_custom_target(${group})
    file(WRITE "${CMAKE_BINARY_DIR}/${group}.txt" "")
endforeach()
package_group(Space Kaiku Viive Sadekone Takaisku Hiukkanen)
package_group(Mix Isku Punnus Puristin Katto Vaakataso Spektriprassi)
package_group(Colour Vari Saro Muotoilija Suodin Tulivuori)
package_group(Motion Keinu Liike Avaruus Silmukka Kudos Hairio)
list(LENGTH packaged count)
if(NOT count EQUAL 22)
    message(FATAL_ERROR "Check plugin list and migration guide")
endif()
