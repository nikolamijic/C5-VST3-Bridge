cmake_minimum_required(VERSION 3.25)

project(C5_VST3_Bridge LANGUAGES C CXX)

set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VSTGUI_SUPPORT ON CACHE BOOL "" FORCE)

add_subdirectory(external/vst3sdk)

smtg_enable_vst3_sdk()

add_subdirectory(src/wrapper)
add_subdirectory(src/host)