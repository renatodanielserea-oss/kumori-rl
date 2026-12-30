cmake_minimum_required(VERSION 3.20)
project(kumori-rl LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Windows-only target
if(NOT WIN32)
    message(FATAL_ERROR "kumori-rl targets Windows x64 only")
endif()

file(GLOB_RECURSE SOURCES
    "core/*.cpp"
    "mechanics/*.cpp"
    "strategy/*.cpp"
    "humanization/*.cpp"
    "memory/*.cpp"
    "input/*.cpp"
    "overlay/*.cpp"
    "math/*.cpp"
    "main.cpp"
)

add_executable(kumori ${SOURCES})
target_include_directories(kumori PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions(kumori PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(kumori PRIVATE setupapi hid d2d1 dwrite)
