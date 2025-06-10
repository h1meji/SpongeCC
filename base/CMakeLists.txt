cmake_minimum_required(VERSION 3.12)
project(SpongeCC_Base VERSION 0.1.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_definitions("NDEBUG")
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# Output directories
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Source files
file(GLOB_RECURSE SOURCE_FILES
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/*.c"
    "${CMAKE_SOURCE_DIR}/vendor/*.cpp"
    "${CMAKE_SOURCE_DIR}/vendor/*.c"
)

# Executable
add_library(SpongeCC_Base SHARED ${SOURCE_FILES})


# Precompiled headers
target_precompile_headers(SpongeCC_Base PRIVATE src/pch.h)

# Link libraries
target_link_libraries(SpongeCC_Base PRIVATE 
    opengl32.lib
    ${CMAKE_SOURCE_DIR}/vendor/minhook/libMinHook.x64.lib
    ${CMAKE_SOURCE_DIR}/vendor/jni/jvm.lib
)

target_compile_definitions(SpongeCC_Base PRIVATE IMGUI_DEFINE_MATH_OPERATORS)

# Include directories
target_include_directories(SpongeCC_Base PRIVATE
    ${CMAKE_SOURCE_DIR}/vendor
    ${CMAKE_SOURCE_DIR}/src
)
