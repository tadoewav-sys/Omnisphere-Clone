cmake_minimum_required(VERSION 3.22)
include(cmake/Product.cmake)
project(${NEXUS_PROJECT_NAME} VERSION ${NEXUS_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)
option(NEXUS_BUILD_PLUGIN "Build the JUCE VST3 and Standalone targets" ON)

add_library(NexusDSP STATIC
    Source/DSP/Oscillator.cpp
    Source/DSP/Envelope.cpp
    Source/DSP/LowPass.cpp
    Source/Core/VoiceEngine.cpp)
target_include_directories(NexusDSP PUBLIC Source)
set_target_properties(NexusDSP PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(BUILD_TESTING)
    add_executable(NexusDSPTests Tests/DSP/DspTests.cpp)
    target_link_libraries(NexusDSPTests PRIVATE NexusDSP)
    add_test(NAME NexusDSP COMMAND NexusDSPTests)
endif()

if(NEXUS_BUILD_PLUGIN)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(JUCE
        URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.12
        URL_HASH SHA256=dec1a8baee5aaec4502b717a421b850e257ab7e9c2efd03766185ec1957cf102)
    FetchContent_MakeAvailable(JUCE)
    configure_file(cmake/Product.h.in Source/Generated/Product.h @ONLY)

    juce_add_plugin(NexusEngine
        PRODUCT_NAME "${NEXUS_PRODUCT_NAME}"
        COMPANY_NAME "${NEXUS_COMPANY_NAME}"
        BUNDLE_ID "${NEXUS_BUNDLE_ID}"
        PLUGIN_MANUFACTURER_CODE ${NEXUS_MANUFACTURER_CODE}
        PLUGIN_CODE ${NEXUS_PLUGIN_CODE}
        FORMATS VST3 Standalone
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        VST3_CATEGORIES Instrument Synth)

    target_sources(NexusEngine PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Core/Parameters.cpp
        Source/UI/Theme.cpp
        Source/UI/Controls.cpp
        Source/UI/Displays.cpp
        Source/UI/Keyboard.cpp)
    target_include_directories(NexusEngine PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/Source/Generated")
    target_compile_definitions(NexusEngine PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_USE_FLAC=0
        JUCE_USE_OGGVORBIS=0)
    target_link_libraries(NexusEngine PRIVATE NexusDSP juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags)

    if(BUILD_TESTING)
        add_executable(NexusProcessorTests Tests/Integration/ProcessorTests.cpp)
        target_include_directories(NexusProcessorTests PRIVATE Source)
        # JUCE module implementations come from the plugin shared-code target.
        target_include_directories(NexusProcessorTests PRIVATE
            "$<TARGET_PROPERTY:juce::juce_audio_utils,INTERFACE_INCLUDE_DIRECTORIES>")
        target_compile_definitions(NexusProcessorTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
        target_link_libraries(NexusProcessorTests PRIVATE NexusEngine)
        add_test(NAME NexusProcessor COMMAND NexusProcessorTests)
    endif()
endif()
