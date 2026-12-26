cmake_minimum_required(VERSION 3.20)

project(C5_VST3_Bridge LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(BridgeHost
    src/host/BridgeHost.cpp
)

target_include_directories(BridgeHost PRIVATE
    src/common
)
