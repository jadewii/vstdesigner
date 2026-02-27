cmake_minimum_required(VERSION 3.22)
project(VSTDesigner VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Universal binary for macOS
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)

# Find JUCE - use same path as JAvi project
set(JUCE_PATH "/Users/jade/JUCE" CACHE PATH "Path to JUCE")
add_subdirectory(${JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE)

# Add the standalone application
juce_add_gui_app(VSTDesigner
    PRODUCT_NAME "Super VST Designer"
    COMPANY_NAME "Jade Audio"
    BUNDLE_ID "com.jadeaudio.vstdesigner"
)

# Source files
target_sources(VSTDesigner PRIVATE
    Source/Main.cpp
    Source/MainComponent.cpp
    Source/MainComponent.h
    Source/CanvasComponent.cpp
    Source/CanvasComponent.h
    Source/ToolboxComponent.cpp
    Source/ToolboxComponent.h
    Source/PropertiesPanel.cpp
    Source/PropertiesPanel.h
    Source/DraggableControl.cpp
    Source/DraggableControl.h
    Source/ProjectData.cpp
    Source/ProjectData.h
    Source/CodeExporter.cpp
    Source/CodeExporter.h
    Source/CodeExporterAPI.cpp
    Source/CodeExporterAPI.h
    Source/PresetManager.cpp
    Source/PresetManager.h
    Source/ReferenceSynth.cpp
    Source/ReferenceSynth.h
)

juce_generate_juce_header(VSTDesigner)

target_compile_definitions(VSTDesigner PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:VSTDesigner,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:VSTDesigner,JUCE_VERSION>"
)

target_link_libraries(VSTDesigner PRIVATE
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_graphics
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
