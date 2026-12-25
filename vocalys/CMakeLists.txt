cmake_minimum_required(VERSION 3.22)
project(Vocalys VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8)
  # Pas de DLL Visual C++ à installer à part
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_executable(engine_test tests/engine_test.cpp)
if(MSVC)
  target_compile_definitions(engine_test PRIVATE _USE_MATH_DEFINES NOMINMAX)
endif()
enable_testing()
add_test(NAME engine COMMAND engine_test)

set(JUCE_DIR "" CACHE PATH "Copie locale de JUCE (sinon téléchargée)")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND PLUGIN_FORMATS AU)
endif()
juce_add_plugin(Vocalys
  COMPANY_NAME "QMtech" BUNDLE_ID com.qmtech.vocalys
  PLUGIN_MANUFACTURER_CODE Qmte PLUGIN_CODE Vcly
  FORMATS ${PLUGIN_FORMATS} PRODUCT_NAME "Vocalys"
  VST3_CATEGORIES Fx "Pitch Shift" Dynamics
  MICROPHONE_PERMISSION_ENABLED TRUE)

set(VOCALYS_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_sources(Vocalys PRIVATE src/Plugin.cpp src/Editor.cpp)
target_compile_definitions(Vocalys PUBLIC ${VOCALYS_DEFS})
target_link_libraries(Vocalys
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Vérifie l'état sauvegardé et photographie l'interface
juce_add_console_app(plugin_test PRODUCT_NAME plugin_test)
target_sources(plugin_test PRIVATE tests/plugin_test.cpp src/Plugin.cpp src/Editor.cpp)
target_compile_definitions(plugin_test PRIVATE ${VOCALYS_DEFS} JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Vocalys")
target_link_libraries(plugin_test PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
