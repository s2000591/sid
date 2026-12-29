cmake_minimum_required(VERSION 3.22)
project(Sid VERSION 0.12.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -pakettia ei tarvita käyttäjän koneella
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(SD_BUILD_TESTS "Build offline render test" OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# reSIDfp (libresidfp, GPLv2+): SID-piirin emulaatio
file(GLOB RESIDFP_SOURCES lib/residfp/*.cpp lib/residfp/resample/*.cpp lib/residfp/residfp/*.cpp)
add_library(residfp STATIC ${RESIDFP_SOURCES})
target_include_directories(residfp PUBLIC lib/residfp)
set_target_properties(residfp PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    # MSVC ilmoittaa muuten __cplusplus-arvoksi 199711, ja reSIDfp luulee kääntäjää C++98:ksi
    target_compile_options(residfp PRIVATE /W0 /O2)
    target_compile_options(residfp PUBLIC /Zc:__cplusplus)
else()
    target_compile_options(residfp PRIVATE -w -O2)
endif()

# Keep Sid as the target and S2k5/Sdx9 as the VST3 identity across renames.
set(SD_PRODUCT_NAME "SID-X")
juce_add_plugin(Sid
    COMPANY_NAME "Attic Workshop"
    PRODUCT_NAME "${SD_PRODUCT_NAME}"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE S2k5
    PLUGIN_CODE Sdx9
    PLUGIN_NAME "${SD_PRODUCT_NAME}"
    BUNDLE_ID "fi.atticworkshop.sidx"
    VST3_CATEGORIES Instrument Synth
    FORMATS VST3 Standalone)

# fontit (SIL OFL, samat kuin Pumissa): IBM Plex Mono ja VT323
juce_add_binary_data(SidFonts SOURCES
    Resources/IBMPlexMono-Regular.ttf
    Resources/IBMPlexMono-Medium.ttf
    Resources/VT323-Regular.ttf)
set_target_properties(SidFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(SD_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/InstrPanel.cpp
    Source/DigiPanel.cpp
    Source/TablePanels.cpp
    Source/ui/Controls.cpp
    Source/ui/SidLook.cpp
    Source/ui/Theme.cpp)
target_sources(Sid PRIVATE ${SD_SOURCES})
target_include_directories(Sid PRIVATE Source lib/kirjasto/include)
target_compile_definitions(Sid PUBLIC
    SD_PRODUCT_NAME="${SD_PRODUCT_NAME}"
    SD_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Sid
    PRIVATE
        residfp
        SidFonts
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(SD_BUILD_TESTS)
    add_executable(TablePlayback tests/table_playback.cpp)
    target_include_directories(TablePlayback PRIVATE Source lib/kirjasto/include)
    target_link_libraries(TablePlayback PRIVATE residfp)

    add_executable(MixMatrix EXCLUDE_FROM_ALL tests/MixMatrix.cpp)
    target_include_directories(MixMatrix PRIVATE Source)
    target_link_libraries(MixMatrix PRIVATE residfp)

    juce_add_console_app(RenderTest PRODUCT_NAME "RenderTest")
    target_sources(RenderTest PRIVATE tests/RenderTest.cpp ${SD_SOURCES})
    target_include_directories(RenderTest PRIVATE Source lib/kirjasto/include)
    target_compile_definitions(RenderTest PRIVATE
        SD_PRODUCT_NAME="${SD_PRODUCT_NAME}"
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 SD_NO_PLUGIN_ENTRY=1 SD_VERSION="${PROJECT_VERSION}")
    target_link_libraries(RenderTest PRIVATE residfp SidFonts juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
