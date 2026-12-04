cmake_minimum_required(VERSION 3.24)

project(OpenRigGuitarStudio VERSION 1.5.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OPENRIG_UNIVERSAL "Build universal macOS binary (arm64 + x86_64)" OFF)
option(OPENRIG_COPY_PLUGIN "Copy built plugins into system plug-in folder" ON)

if (APPLE AND OPENRIG_UNIVERSAL)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures for macOS" FORCE)
endif()

if (APPLE)
    set(OPENRIG_PLUGIN_FORMATS VST3 AU Standalone)
else()
    set(OPENRIG_PLUGIN_FORMATS VST3 Standalone)
endif()

add_subdirectory(third_party/JUCE)

# Neural Amp Modeler Core static library (MIT license, sdatkinson/NeuralAmpModelerCore)
set(NAM_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/NeuralAmpModelerCore")
file(GLOB NAM_CORE_SOURCES
    "${NAM_ROOT}/NAM/*.cpp"
    "${NAM_ROOT}/NAM/wavenet/*.cpp"
)

add_library(nam_core STATIC ${NAM_CORE_SOURCES})
target_include_directories(nam_core
    SYSTEM PUBLIC
        "${NAM_ROOT}"
        "${NAM_ROOT}/Dependencies/eigen"
        "${NAM_ROOT}/Dependencies/nlohmann"
)
target_compile_definitions(nam_core PUBLIC NAM_ENABLE_A2_FAST)
if (WIN32)
    target_compile_definitions(nam_core PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
if (MSVC)
    target_compile_options(nam_core PRIVATE /O2 /W0 /bigobj)
else()
    target_compile_options(nam_core PRIVATE -O3 -fPIC -Wno-everything)
endif()
set_target_properties(nam_core PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    POSITION_INDEPENDENT_CODE ON
)

juce_add_plugin(OpenRigGuitarStudio
    COMPANY_NAME "OpenRig Audio"
    COMPANY_COPYRIGHT "Copyright (c) 2026 Brian DiMaria (youknowhim@gmail.com)"
    COMPANY_WEBSITE "https://github.com/YouKnowHimBilly/openrig-guitar-studio"
    BUNDLE_ID "com.openrigaudio.openrigguitarstudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${OPENRIG_COPY_PLUGIN}
    PLUGIN_MANUFACTURER_CODE Oprg
    PLUGIN_CODE Orgs
    FORMATS ${OPENRIG_PLUGIN_FORMATS}
    PRODUCT_NAME "OpenRig Guitar Studio"
    VST3_CATEGORIES Fx Guitar Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect
)

target_sources(OpenRigGuitarStudio
    PRIVATE
        source/PluginProcessor.cpp
        source/ui/PluginEditor.cpp
)

target_include_directories(OpenRigGuitarStudio
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source
)

target_compile_definitions(OpenRigGuitarStudio
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_MODAL_LOOPS_PERMITTED=0
        OPENRIG_VERSION_STRING="${PROJECT_VERSION}"
        $<$<BOOL:${WIN32}>:NOMINMAX>
        $<$<BOOL:${WIN32}>:WIN32_LEAN_AND_MEAN>
)

target_link_libraries(OpenRigGuitarStudio
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        "$<LINK_LIBRARY:WHOLE_ARCHIVE,nam_core>"
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Unit test suite (DSP + Processor + NAM + State + Presets)
juce_add_console_app(OpenRigDspTests
    PRODUCT_NAME "OpenRigDspTests"
)

target_sources(OpenRigDspTests
    PRIVATE
        tests/DspTests.cpp
        source/PluginProcessor.cpp
        source/ui/PluginEditor.cpp
)

target_include_directories(OpenRigDspTests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source
)

target_compile_definitions(OpenRigDspTests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_MODAL_LOOPS_PERMITTED=0
        OPENRIG_VERSION_STRING="${PROJECT_VERSION}"
        OPENRIG_EXAMPLE_NAM_DIR="${NAM_ROOT}/example_models"
        $<$<BOOL:${WIN32}>:NOMINMAX>
        $<$<BOOL:${WIN32}>:WIN32_LEAN_AND_MEAN>
)

target_link_libraries(OpenRigDspTests
    PRIVATE
        "$<LINK_LIBRARY:WHOLE_ARCHIVE,nam_core>"
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
)

# Real VST3 Host Smoke Test (loads the compiled .vst3 binary and processes audio through it)
juce_add_console_app(OpenRigVst3HostTest
    PRODUCT_NAME "OpenRigVst3HostTest"
)

target_sources(OpenRigVst3HostTest
    PRIVATE
        tests/Vst3HostSmokeTest.cpp
)

target_compile_definitions(OpenRigVst3HostTest
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_PLUGINHOST_VST3=1
        JUCE_VST3_CAN_REPLACE_VST2=0
        $<$<BOOL:${WIN32}>:NOMINMAX>
        $<$<BOOL:${WIN32}>:WIN32_LEAN_AND_MEAN>
)

target_link_libraries(OpenRigVst3HostTest
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_recommended_config_flags
)
