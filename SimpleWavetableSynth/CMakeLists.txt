cmake_minimum_required(VERSION 3.15)

set(CMAKE_OSX_DEPLOYMENT_TARGET 10.13 CACHE STRING "")

project(SimpleWavetableSynth VERSION 1.0.0.0 DESCRIPTION "SWS-style Wavetable VST3 built on SimpleSynth")

add_compile_definitions(NTDDI_VERSION=0x0A000003)

# VST 3 SDK (mirrors SimpleSynth/vst/CMakeLists.txt)
set(VST3_SDK_PATH "${REFERENCE_DIR}/VST_SDK/vst3sdk")
if(NOT EXISTS ${VST3_SDK_PATH})
    message(FATAL_ERROR "VST3 SDK not found at ${VST3_SDK_PATH}")
endif()

# The VST3 SDK may already have been added by another plug-in project in the
# same build (e.g. SimpleSynth/vst). Adding it twice creates duplicate CMake
# targets (sdk, vstgui, validator, ...), so only add it once.
if(NOT TARGET sdk)
    add_subdirectory(${VST3_SDK_PATH} ${PROJECT_BINARY_DIR}/vst3sdk)
    smtg_enable_vst3_sdk()
else()
    # smtg_enable_vst3_sdk() only sets variables in the caller's scope (it does
    # not add targets). Calling it here restores public_sdk_SOURCE_DIR (needed
    # for dllmain.cpp) and CMAKE_CONFIGURATION_TYPES (needed for the correct
    # VST3 bundle output path) when the SDK was added by another project.
    smtg_enable_vst3_sdk()
endif()

# Plugin sources
file(GLOB_RECURSE PLUGIN_SRC "source/*.h" "source/*.cpp")

# SimpleSynth framework + SimpleDSP modules
file(GLOB_RECURSE YZRUTIL_SRC
    "${CMAKE_SOURCE_DIR}/yzrutil/main/*.h"
    "${CMAKE_SOURCE_DIR}/yzrutil/main/*.hpp"
    "${CMAKE_SOURCE_DIR}/yzrutil/main/*.cpp"
)
file(GLOB_RECURSE SIMPLEDSP_SRC
    "${CMAKE_SOURCE_DIR}/SimpleDSP/main/*.h"
    "${CMAKE_SOURCE_DIR}/SimpleDSP/main/*.hpp"
    "${CMAKE_SOURCE_DIR}/SimpleDSP/main/*.cpp"
)
file(GLOB_RECURSE SIMPLESYNTH_SRC
    "${CMAKE_SOURCE_DIR}/SimpleSynth/main/*.h"
    "${CMAKE_SOURCE_DIR}/SimpleSynth/main/*.hpp"
    "${CMAKE_SOURCE_DIR}/SimpleSynth/main/*.cpp"
)

smtg_add_vst3plugin(${PROJECT_NAME} ${PLUGIN_SRC} ${YZRUTIL_SRC} ${SIMPLEDSP_SRC} ${SIMPLESYNTH_SRC})
target_link_libraries(${PROJECT_NAME} PRIVATE sdk)

set(SMTG_ENABLE_VSTGUI_SUPPORT 1)
if(SMTG_ENABLE_VSTGUI_SUPPORT)
    set(SMTG_VSTGUI_ROOT "${VST3_SDK_PATH}/vstgui4/vstgui")
    target_sources(${PROJECT_NAME} PRIVATE resource/editor.uidesc)
    target_link_libraries(${PROJECT_NAME} PRIVATE vstgui_support)
    smtg_target_add_plugin_resources(${PROJECT_NAME}
        RESOURCES
            "resource/editor.uidesc"
            "resource/5E2A1C347B9D4E2F8A1C3D4E5F607182_snapshot.png"
            "resource/5E2A1C347B9D4E2F8A1C3D4E5F607182_snapshot_2.0x.png"
    )
endif()

smtg_target_configure_version_file(${PROJECT_NAME})

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/yzrutil/main"
    "${CMAKE_SOURCE_DIR}/SimpleDSP/main"
    "${CMAKE_SOURCE_DIR}/SimpleSynth/main"
    "${CMAKE_CURRENT_SOURCE_DIR}/source"
)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/yzrutil/main/yzrutil.h"
    "${CMAKE_SOURCE_DIR}/SimpleSynth/main/SimpleSynth.h"
)

if(WIN32)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        UNICODE
        _UNICODE
        _CRT_SECURE_NO_WARNINGS
    )
    set_target_properties(${PROJECT_NAME} PROPERTIES
        LINK_FLAGS "/MANIFEST:NO /LTCG"
    )
endif()
