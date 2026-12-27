cmake_minimum_required(VERSION 3.22)

# Runtime MSVC statique : aucun « Visual C++ Redistributable » à installer.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(DynamicNotch VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(DYNAMICNOTCH_COPY_PLUGIN "Copier le VST3 dans le dossier système après compilation (droits admin sous Windows)" OFF)

# JUCE : dossier local JUCE/ s'il existe, sinon téléchargement de la version testée.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(MSVC)
    add_compile_options(/utf-8)
endif()

set(DN_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0
    DN_VERSION="${PROJECT_VERSION}")

set(DN_SHARED_SOURCES
    Source/DynamicNotchCore.cpp
    Source/DynamicNotchEngine.cpp
    Source/PeakFinder.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
    Source/SpectrumDisplay.cpp)

# ---------------------------------------------------------------- Plugin VST3
juce_add_plugin(DynamicNotch
    COMPANY_NAME "DynamicNotch"
    BUNDLE_ID com.echomatras.dynamicnotch
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${DYNAMICNOTCH_COPY_PLUGIN}
    PLUGIN_MANUFACTURER_CODE Dync
    PLUGIN_CODE Dntc
    FORMATS VST3
    VST3_CATEGORIES Fx EQ Restoration
    PRODUCT_NAME "DynamicNotch")

target_sources(DynamicNotch PRIVATE ${DN_SHARED_SOURCES})
target_compile_definitions(DynamicNotch PUBLIC ${DN_DEFINITIONS})
target_link_libraries(DynamicNotch
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ------------------------------------------------- Application autonome (.exe)
juce_add_gui_app(DynamicNotchApp
    PRODUCT_NAME "DynamicNotch"
    COMPANY_NAME "DynamicNotch"
    BUNDLE_ID com.echomatras.dynamicnotch.app
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png")

target_sources(DynamicNotchApp PRIVATE
    ${DN_SHARED_SOURCES}
    App/Main.cpp
    App/MainComponent.cpp
    App/OfflineRenderer.cpp)
target_include_directories(DynamicNotchApp PRIVATE Source)
target_compile_definitions(DynamicNotchApp PRIVATE ${DN_DEFINITIONS}
    JUCE_ASIO=1)    # SDK ASIO fourni par JUCE, sous GPLv3 ici
target_link_libraries(DynamicNotchApp PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------- Tests
enable_testing()
add_executable(CoreTests tests/CoreTests.cpp Source/DynamicNotchCore.cpp Source/DynamicNotchEngine.cpp Source/PeakFinder.cpp)
add_test(NAME CoreTests COMMAND CoreTests)
