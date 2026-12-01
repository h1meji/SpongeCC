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

# Embedded mappings: regenerate src/java/rsc.h from mappings/*.json
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(MAPPINGS_DIR ${CMAKE_SOURCE_DIR}/../mappings)
set(MAPPINGS_HEADER ${CMAKE_SOURCE_DIR}/src/java/rsc.h)
file(GLOB_RECURSE MAPPINGS_JSON CONFIGURE_DEPENDS "${MAPPINGS_DIR}/*.json")
add_custom_command(
    OUTPUT ${MAPPINGS_HEADER}
    # The script scans its working directory for .json files
    COMMAND ${CMAKE_COMMAND} -E env PYTHONIOENCODING=utf-8
            ${Python3_EXECUTABLE} ${MAPPINGS_DIR}/json_to_cpp_hex.py ${MAPPINGS_HEADER}
    WORKING_DIRECTORY ${MAPPINGS_DIR}
    DEPENDS ${MAPPINGS_DIR}/json_to_cpp_hex.py ${MAPPINGS_JSON}
    COMMENT "Generating rsc.h from mappings"
    VERBATIM
)
add_custom_target(GenerateMappings DEPENDS ${MAPPINGS_HEADER})
add_dependencies(SpongeCC_Base GenerateMappings)

# Precompiled headers
target_precompile_headers(SpongeCC_Base PRIVATE src/pch.h)

# MinHook: the prebuilt .lib is MSVC-only, so other compilers build it from source
if(MSVC)
    set(MINHOOK_LIB ${CMAKE_SOURCE_DIR}/vendor/minhook/libMinHook.x64.lib)
else()
    enable_language(C)
    include(FetchContent)
    FetchContent_Declare(minhook
        URL https://github.com/TsudaKageyu/minhook/archive/refs/tags/v1.3.3.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    # Populate only (don't add_subdirectory upstream's CMakeLists); we build the sources ourselves
    if(POLICY CMP0169)
        cmake_policy(SET CMP0169 OLD)
    endif()
    FetchContent_GetProperties(minhook)
    if(NOT minhook_POPULATED)
        FetchContent_Populate(minhook)
    endif()
    add_library(minhook STATIC
        ${minhook_SOURCE_DIR}/src/buffer.c
        ${minhook_SOURCE_DIR}/src/hook.c
        ${minhook_SOURCE_DIR}/src/trampoline.c
        ${minhook_SOURCE_DIR}/src/hde/hde64.c
    )
    target_include_directories(minhook PRIVATE ${minhook_SOURCE_DIR}/include)
    set(MINHOOK_LIB minhook)

    # Self-contained DLL: no libstdc++/libgcc/winpthread DLLs needed in the game process
    target_link_options(SpongeCC_Base PRIVATE -static)
    set_target_properties(SpongeCC_Base PROPERTIES PREFIX "")
endif()

# Link libraries
target_link_libraries(SpongeCC_Base PRIVATE
    opengl32
    dwmapi
    atomic
    ${MINHOOK_LIB}
    ${CMAKE_SOURCE_DIR}/vendor/jni/jvm.lib
)

target_compile_definitions(SpongeCC_Base PRIVATE IMGUI_DEFINE_MATH_OPERATORS)

# Include directories
target_include_directories(SpongeCC_Base PRIVATE
    ${CMAKE_SOURCE_DIR}/vendor
    ${CMAKE_SOURCE_DIR}/src
)
