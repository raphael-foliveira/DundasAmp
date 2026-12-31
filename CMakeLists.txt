cmake_minimum_required(VERSION 3.25)
# Embed MSVC debug information to avoid the compiler PDB service during
# CMake's compiler checks and object compilation. Respect explicit overrides.
if(NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT Embedded)
endif()
project(DundasAmp VERSION 0.2.0 LANGUAGES C CXX)



set(VST3_SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../vst3sdk" CACHE PATH "Steinberg VST3 SDK")
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR ON CACHE BOOL "")
set(SMTG_USE_STATIC_CRT ON CACHE BOOL "" FORCE)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_subdirectory("${VST3_SDK_PATH}" sdk)
list(APPEND CMAKE_MODULE_PATH "${VST3_SDK_PATH}/cmake/modules")
set(public_sdk_SOURCE_DIR "${VST3_SDK_PATH}/public.sdk")
include(SMTG_AddVST3Library)

smtg_add_vst3plugin(DundasAmp Plugin.cpp Editor.cpp Dsp.h Plugin.h Params.h LevelMeter.h Impulse.h "${public_sdk_SOURCE_DIR}/source/vst/vstsinglecomponenteffect.cpp")
get_property(dundasamp_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(SMTG_CREATE_BUNDLE_FOR_WINDOWS AND NOT dundasamp_multi_config)
    # The SDK sets the bundle's binary directory only for multi-config generators.
    get_target_property(dundasamp_bundle DundasAmp SMTG_PLUGIN_PACKAGE_PATH)
    get_target_property(dundasamp_contents DundasAmp SMTG_PLUGIN_PACKAGE_CONTENTS)
    get_target_property(dundasamp_arch DundasAmp SMTG_WIN_ARCHITECTURE_NAME)
    set_property(TARGET DundasAmp PROPERTY LIBRARY_OUTPUT_DIRECTORY
        "${dundasamp_bundle}/${dundasamp_contents}/${dundasamp_arch}")
endif()
if(MSVC AND CMAKE_MSVC_DEBUG_INFORMATION_FORMAT STREQUAL "Embedded")
    # The SDK adds /Zi after CMake's /Z7 for plug-in Release targets.
    get_target_property(dundasamp_compile_options DundasAmp COMPILE_OPTIONS)
    list(REMOVE_ITEM dundasamp_compile_options "$<$<CONFIG:RELEASE>:/Zi>")
    set_property(TARGET DundasAmp PROPERTY COMPILE_OPTIONS "${dundasamp_compile_options}")
endif()
target_link_libraries(DundasAmp PRIVATE sdk)
target_compile_features(DundasAmp PRIVATE cxx_std_17)

target_link_libraries(DundasAmp PRIVATE gdiplus comdlg32 shell32)
target_compile_definitions(DundasAmp PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_compile_options(DundasAmp PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

if(MSVC)
    target_link_options(DundasAmp PRIVATE /PDBALTPATH:%_PDB%)
endif()
smtg_target_configure_version_file(DundasAmp)
smtg_target_add_plugin_resources(DundasAmp RESOURCES "${VST3_SDK_PATH}/LICENSE.txt")


include(CTest)
if(BUILD_TESTING)
    add_executable(DspTests DspTests.cpp)
    target_compile_features(DspTests PRIVATE cxx_std_17)
    target_compile_definitions(DspTests PRIVATE NOMINMAX)
    add_test(NAME SignalPath COMMAND DspTests)
    add_executable(EditorTests EditorTests.cpp "${public_sdk_SOURCE_DIR}/source/common/memorystream.cpp")
    target_compile_features(EditorTests PRIVATE cxx_std_17)
    target_compile_definitions(EditorTests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(EditorTests PRIVATE sdk sdk_hosting gdiplus)
    add_dependencies(EditorTests DundasAmp)
    add_test(NAME Editor COMMAND EditorTests "$<TARGET_FILE:DundasAmp>")
endif()
