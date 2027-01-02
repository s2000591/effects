cmake_minimum_required(VERSION 3.22)
project(Effects VERSION 0.10.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8 /bigobj)
endif()
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -uudelleenjakelua ei tarvita
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(FX_BUILD_TESTS "Build plugin and DSP tests" OFF)
option(FX_DSP_ONLY "Test the processors without JUCE" OFF)
if(FX_BUILD_TESTS OR FX_DSP_ONLY)
    enable_testing()
endif()

# yhteinen kirjasto (git submodule)
set(KIRJASTO ${CMAKE_CURRENT_SOURCE_DIR}/lib/kirjasto/include)
if(NOT EXISTS ${KIRJASTO}/Delays.h)
    message(FATAL_ERROR "Kirjasto puuttuu: aja  git submodule update --init")
endif()

add_library(StudioDSP STATIC Source/Studio/Collection.cpp)
target_include_directories(StudioDSP PUBLIC ${KIRJASTO})
set_target_properties(StudioDSP PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(FX_BUILD_TESTS OR FX_DSP_ONLY)
    foreach(test EffectTraceTest SadekoneMapTest MonitorTest VaihemittariTest AutoGainTest AlgoTest StudioTest HiukkanenTest PuristinTest SpectrumTest MixTest)
        add_executable(${test} tests/${test}.cpp)
        target_include_directories(${test} PRIVATE ${KIRJASTO})
        add_test(NAME ${test} COMMAND ${test})
    endforeach()
    foreach(test InspectionTest MasteringTest MixToolsTest audioqa_test)
        add_executable(${test} lib/kirjasto/tests/${test}.cpp)
        target_include_directories(${test} PRIVATE ${KIRJASTO})
        add_test(NAME ${test} COMMAND ${test})
    endforeach()
    target_link_libraries(StudioTest PRIVATE StudioDSP)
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

# Common and Fx each define their own fxp processor types. Build the shared
# panel against exactly one private processor family per target.
function(fx_panel target family)
    target_sources(${target} PRIVATE Source/UI/FxPanel.cpp Source/${family}/FxEditor.cpp)
    target_include_directories(${target} PRIVATE Source/${family})
endfunction()

# fx_plugin(<nimi> <koodi> <hakemisto>): yhteinen runko, algoritmit hakemistosta Source/<hakemisto>
function(fx_plugin NAME CODE DIR)
    set(categories Fx ${ARGN})
    if(ARGC EQUAL 3)
        set(categories Fx Reverb Delay)
    endif()
    juce_add_plugin(${NAME}
        COMPANY_NAME "Attic Workshop"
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
        Source/Common/FxProcessor.cpp)
    fx_panel(${NAME} Common)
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

function(insert_fx name code category)
    juce_add_plugin(${name}
        COMPANY_NAME "Attic Workshop" PRODUCT_NAME "${name}"
        PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE ${code}
        IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE FORMATS VST3
        VST3_CATEGORIES Fx ${category})
    target_sources(${name} PRIVATE Source/Studio/Plugin.cpp Source/Fx/FxProcessor.cpp)
    fx_panel(${name} Fx)
    target_include_directories(${name} PRIVATE ${KIRJASTO})
    target_compile_definitions(${name} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${name} PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
    target_link_libraries(${name} PRIVATE StudioDSP)
endfunction()

fx_plugin(Kaiku Kai1 Kaiku Reverb)
fx_plugin(Viive Vii1 Viive Delay)
fx_plugin(Sadekone Sad1 Sadekone Delay)
fx_plugin(Takaisku Tks1 Takaisku Filter)

insert_fx(Isku Isk9 Dynamics)
insert_fx(Vari Var9 Distortion)
insert_fx(Saro Sar9 Distortion)
insert_fx(Muotoilija Muo9 Distortion)
insert_fx(Keinu Kei9 Modulation)
insert_fx(Liike Lii9 Modulation)
insert_fx(Avaruus Ava9 Spatial)
insert_fx(Suodin Suo9 Filter)
insert_fx(Tulivuori Tul9 Filter)
insert_fx(Silmukka Sil9 Delay)
insert_fx(Kudos Kud9 Other)
insert_fx(Hairio Hai9 Other)

# käyttöliittymän kuvakaappaukset (kehitysapu, ei Windows-buildissa)
option(FX_BUILD_SNAPSHOT "Build UI snapshot tool" OFF)
if(FX_BUILD_SNAPSHOT)
    foreach(tool Snapshot InsertSnapshot)
        juce_add_console_app(${tool} PRODUCT_NAME "${tool}")
        if(tool STREQUAL "Snapshot")
            set(family Common)
        else()
            set(family Fx)
            target_compile_definitions(${tool} PRIVATE FX_INSERT_SNAPSHOT=1 JucePlugin_Name="Snapshot" JucePlugin_PluginCode=1234)
            target_link_libraries(${tool} PRIVATE StudioDSP)
        endif()
        fx_panel(${tool} ${family})
        target_sources(${tool} PRIVATE tools/Snapshot.cpp Source/${family}/FxProcessor.cpp)
        target_include_directories(${tool} PRIVATE ${KIRJASTO})
        target_compile_definitions(${tool} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_VersionString="dev")
        target_link_libraries(${tool} PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
    endforeach()
endif()

juce_add_plugin(Hiukkanen
    COMPANY_NAME "Attic Workshop" PRODUCT_NAME "Hiukkanen"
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
    COMPANY_NAME "Attic Workshop" PRODUCT_NAME "Puristin"
    PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE Pur7
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE FORMATS VST3
    VST3_CATEGORIES Fx Dynamics)
target_sources(Puristin PRIVATE Source/Puristin/Plugin.cpp)
target_compile_definitions(Puristin PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Puristin PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
function(mixing_fx name code category source kind)
    juce_add_plugin(${name}
        COMPANY_NAME "Attic Workshop" PRODUCT_NAME "${name}"
        PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE ${code}
        IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE FORMATS VST3
        VST3_CATEGORIES Fx ${category})
    target_include_directories(${name} PRIVATE ${KIRJASTO})
    target_sources(${name} PRIVATE Source/${source}/Plugin.cpp)
    target_compile_definitions(${name} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 PRIVATE MIX_KIND=${kind})
    target_link_libraries(${name} PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endfunction()
mixing_fx(Spektriprassi Spx8 Dynamics Spektrip 0)
mixing_fx(Punnus Pun8 Dynamics Mix 0)
mixing_fx(Vaihemittari Vhm9 Tools Vaihemittari 0)
mixing_fx(Vaakataso Vaa8 Spatial Mix 1)
mixing_fx(Katto Kto8 Dynamics Mix 2)
mixing_fx(Riivinrauta Rii1 Tools Tutka 0)
mixing_fx(Mastermittari Mtr1 Analyzer Tutka 1)
mixing_fx(Peitto Pei1 Analyzer Tutka 2)
mixing_fx(Vaisto Vst9 Dynamics Tutka 3)
mixing_fx(Leikkuri Lek1 Distortion Tutka 4)
mixing_fx(Vertailu Ver1 Tools Tutka 5)

mixing_fx(Paino Pno2 Analyzer Lab 0)
target_link_libraries(Paino PRIVATE juce::juce_dsp)
mixing_fx(Leveys Lev2 Analyzer Lab 1)
target_link_libraries(Leveys PRIVATE juce::juce_dsp)
mixing_fx(Hanta Hnt2 Analyzer Lab 2)
target_link_libraries(Hanta PRIVATE juce::juce_dsp)
mixing_fx(Portti Prt2 Dynamics Lab 3)
target_link_libraries(Portti PRIVATE juce::juce_dsp)
mixing_fx(Silottaja Slt2 Dynamics Lab 4)
target_link_libraries(Silottaja PRIVATE juce::juce_dsp)
mixing_fx(Sihti Sih2 Dynamics Lab 5)
target_link_libraries(Sihti PRIVATE juce::juce_dsp)
mixing_fx(Ojentaja Oje2 Dynamics Lab 6)
target_link_libraries(Ojentaja PRIVATE juce::juce_dsp)
mixing_fx(Erottelija Ero2 Dynamics Lab 7)
target_link_libraries(Erottelija PRIVATE juce::juce_dsp)
mixing_fx(Ankkuri Ank2 Dynamics Lab 8)
target_link_libraries(Ankkuri PRIVATE juce::juce_dsp)
mixing_fx(Kuivain Kui2 Dynamics Lab 9)
target_link_libraries(Kuivain PRIVATE juce::juce_dsp)
mixing_fx(Puhdistaja Puh2 Dynamics Lab 10)
target_link_libraries(Puhdistaja PRIVATE juce::juce_dsp)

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
foreach(group Space Mix Colour Motion Tutka Lab Repair)
    add_custom_target(${group})
    file(WRITE "${CMAKE_BINARY_DIR}/${group}.txt" "")
endforeach()
package_group(Space Kaiku Viive Sadekone Takaisku Hiukkanen)
package_group(Mix Vaihemittari Isku Punnus Puristin Katto Vaakataso Spektriprassi)
package_group(Tutka Riivinrauta Mastermittari Peitto Vaisto Leikkuri Vertailu)
package_group(Colour Vari Saro Muotoilija Suodin Tulivuori)
package_group(Motion Keinu Liike Avaruus Silmukka Kudos Hairio)
package_group(Lab Paino Leveys Hanta Portti Silottaja Sihti)
package_group(Repair Ojentaja Erottelija Ankkuri Kuivain Puhdistaja)
list(LENGTH packaged count)
if(NOT count EQUAL 40)
    message(FATAL_ERROR "Check plugin list and migration guide")
endif()

if(FX_BUILD_TESTS AND WIN32)
    add_subdirectory(lib/kirjasto/tools/qa)
    juce_add_console_app(MixHostTest PRODUCT_NAME "MixHostTest")
    target_sources(MixHostTest PRIVATE tests/MixHostTest.cpp)
    target_compile_definitions(MixHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(MixHostTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
    add_dependencies(Mix MixHostTest)
    add_dependencies(Tutka MixHostTest)
endif()

if(FX_BUILD_SNAPSHOT)
    juce_add_console_app(LabSnapshot PRODUCT_NAME "LabSnapshot")
    target_sources(LabSnapshot PRIVATE tests/LabSnapshot.cpp)
    target_compile_definitions(LabSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(LabSnapshot PRIVATE juce::juce_audio_utils juce::juce_dsp)
endif()
