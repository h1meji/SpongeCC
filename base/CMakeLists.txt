cmake_minimum_required(VERSION 3.21)

# client/ and base/ share this file; only the project name differs.
project(SpongeCC_Base VERSION 0.1.0 LANGUAGES C CXX)

# ---------------------------------------------------------------------------
# Global settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # IntelliSense reads build/compile_commands.json

# Single-config generators (Ninja, Makefiles): default to Debug (console + logging).
# Release defines NDEBUG through CMake's own Release flags.
get_property(SPONGE_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT SPONGE_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()
message(STATUS "Target: ${PROJECT_NAME}, build type: ${CMAKE_BUILD_TYPE}")

# MSVC: link the CRT statically, so the DLL needs no VC++ redistributable (matches the GCC build)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ---------------------------------------------------------------------------
# MinHook (built from source with every compiler, so it always matches our CRT)
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(minhook
    URL      https://github.com/TsudaKageyu/minhook/archive/refs/tags/v1.3.3.tar.gz
    URL_HASH SHA256=5bec16358ec9086d4593124bf558635e89135abea2c76e5761ecaf09f4546b19
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(minhook) # the archive has no CMakeLists.txt, so this only downloads it

add_library(minhook STATIC
    ${minhook_SOURCE_DIR}/src/buffer.c
    ${minhook_SOURCE_DIR}/src/hook.c
    ${minhook_SOURCE_DIR}/src/trampoline.c
    ${minhook_SOURCE_DIR}/src/hde/hde64.c
)
target_include_directories(minhook PRIVATE ${minhook_SOURCE_DIR}/include)

# ---------------------------------------------------------------------------
# Embedded mappings: generate rsc.h from ../mappings/*.json into the build tree
# ---------------------------------------------------------------------------
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(MAPPINGS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../mappings)
set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
set(MAPPINGS_HEADER ${GENERATED_DIR}/java/rsc.h)
file(MAKE_DIRECTORY ${GENERATED_DIR}/java)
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

# ---------------------------------------------------------------------------
# The DLL
# ---------------------------------------------------------------------------
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)
file(GLOB_RECURSE VENDOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/*.c"
)

add_library(${PROJECT_NAME} SHARED ${PROJECT_SOURCES} ${VENDOR_SOURCES} ${MAPPINGS_HEADER})

target_precompile_headers(${PROJECT_NAME} PRIVATE src/pch.h)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${GENERATED_DIR}
)

target_compile_definitions(${PROJECT_NAME} PRIVATE IMGUI_DEFINE_MATH_OPERATORS)

# Warnings for our own code only; third-party code in vendor/ is compiled quietly
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8 /permissive- /MP)
    set_source_files_properties(${VENDOR_SOURCES} PROPERTIES COMPILE_OPTIONS "/W0")
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
    set_source_files_properties(${VENDOR_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    minhook
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor/jni/jvm.lib
    opengl32
    dwmapi
)

if(NOT MSVC)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        atomic # std::atomic on types that aren't lock-free (e.g. std::atomic<Vector3>)
    )
    target_link_options(${PROJECT_NAME} PRIVATE
        -static                       # no libstdc++/libgcc/winpthread DLLs needed in the game process
        $<$<CONFIG:Release,MinSizeRel>:-s> # strip symbols from release builds
    )
    # MinGW would otherwise name it libSpongeCC.dll
    set_target_properties(${PROJECT_NAME} PROPERTIES PREFIX "" IMPORT_PREFIX "")
endif()
