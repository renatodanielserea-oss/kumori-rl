cmake_minimum_required(VERSION 3.20)
project(kumori-wz LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(NOT WIN32)
    message(FATAL_ERROR "kumori-wz targets Windows x64 only")
endif()

file(GLOB_RECURSE SOURCES
    "core/*.cpp"
    "memory/*.cpp"
    "overlay/*.cpp"
    "features/*.cpp"
    "humanization/*.cpp"
    "input/*.cpp"
    "config/*.cpp"
    "main.cpp"
)

add_executable(kumori-wz ${SOURCES})
target_include_directories(kumori-wz PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions(kumori-wz PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(kumori-wz PRIVATE
    d3d11
    dxgi
    d3dcompiler
    dwmapi
    setupapi
    hid
)
