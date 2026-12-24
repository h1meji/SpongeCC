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
# Third-party dependencies, downloaded at configure time into the build tree
#
# Every download is pinned to a version and its SHA256, so builds are reproducible. To update one,
# change its version (or commit) below together with its hash; the next configure fetches it.
# Downloads are cached in the build directory and only fetched again when the version changes.
# ---------------------------------------------------------------------------
include(FetchContent)

set(SPONGE_MINHOOK_VERSION 1.3.3)
set(SPONGE_MINHOOK_SHA256 5bec16358ec9086d4593124bf558635e89135abea2c76e5761ecaf09f4546b19)

set(SPONGE_IMGUI_VERSION 1.92.5)
set(SPONGE_IMGUI_SHA256 0eb50fe9aeba1a51f96b5843c7f630a32ed2e9362d693c61b87e4fa870cf826d)

set(SPONGE_JSON_VERSION 3.12.0)
set(SPONGE_JSON_SHA256 aaf127c04cb31c406e5b04a63f1ae89369fccde6d8fa7cdda1ed4f32dfc5de63)
set(SPONGE_JSON_FWD_SHA256 fb6aa70cbece087f37ab4685c182b287c53be54f785f981b9db9d30d2d028b37)

set(SPONGE_STB_COMMIT 21866938dc8288aec83f31bb02e655a0d3847cd7) # stb_image v2.34
set(SPONGE_STB_IMAGE_SHA256 dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020)

# JNI/JVMTI headers come from a JDK 8 (what Minecraft 1.8.9 runs on). Without SPONGE_JDK_DIR, Eclipse Temurin 8
# is downloaded once (~100 MB). Point SPONGE_JDK_DIR at a local JDK to skip the download.
set(SPONGE_JDK_VERSION 8u514b01)
set(SPONGE_JDK_URL https://github.com/adoptium/temurin8-binaries/releases/download/jdk8u514-b01/OpenJDK8U-jdk_x64_windows_hotspot_${SPONGE_JDK_VERSION}.zip)
set(SPONGE_JDK_SHA256 c26f8d03fdebd096851fd1affedf1bffea065073931caa898ea4af64d06e8a47)
set(SPONGE_JDK_DIR "" CACHE PATH "Local JDK to take the JNI headers from (empty: download Temurin 8)")

# Headers are laid out here the way the sources include them: <imgui/...>, <jni/...>, <nlohmann/...>, <stb/...>
set(SPONGE_VENDOR_DIR ${CMAKE_BINARY_DIR}/vendor)

# Copies files into SPONGE_VENDOR_DIR/<subdir>, again whenever the source changes
function(sponge_vendor_copy subdir)
    foreach(file IN LISTS ARGN)
        if(NOT EXISTS ${file})
            message(FATAL_ERROR "Missing dependency file: ${file}")
        endif()
        get_filename_component(name ${file} NAME)
        configure_file(${file} ${SPONGE_VENDOR_DIR}/${subdir}/${name} COPYONLY)
    endforeach()
endfunction()

# Single files: skipped when the file is already there with the expected hash
function(sponge_vendor_download url subdir sha256)
    get_filename_component(name ${url} NAME)
    file(DOWNLOAD ${url} ${SPONGE_VENDOR_DIR}/${subdir}/${name} EXPECTED_HASH SHA256=${sha256} TLS_VERIFY ON)
endfunction()

# MinHook (built from source with every compiler, so it always matches our CRT)
FetchContent_Declare(minhook
    URL      https://github.com/TsudaKageyu/minhook/archive/refs/tags/v${SPONGE_MINHOOK_VERSION}.tar.gz
    URL_HASH SHA256=${SPONGE_MINHOOK_SHA256}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(minhook) # the archive has no CMakeLists.txt, so this only downloads it

add_library(minhook STATIC
    ${minhook_SOURCE_DIR}/src/buffer.c
    ${minhook_SOURCE_DIR}/src/hook.c
    ${minhook_SOURCE_DIR}/src/trampoline.c
    ${minhook_SOURCE_DIR}/src/hde/hde64.c
)
target_include_directories(minhook PUBLIC ${minhook_SOURCE_DIR}/include) # <MinHook.h>

# Dear ImGui: core + the Win32 and OpenGL2 backends
FetchContent_Declare(imgui
    URL      https://github.com/ocornut/imgui/archive/refs/tags/v${SPONGE_IMGUI_VERSION}.tar.gz
    URL_HASH SHA256=${SPONGE_IMGUI_SHA256}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(imgui) # no CMakeLists.txt either

set(SPONGE_IMGUI_FILES
    imconfig.h imgui.h imgui_internal.h imstb_rectpack.h imstb_textedit.h imstb_truetype.h
    imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp
    backends/imgui_impl_win32.h backends/imgui_impl_win32.cpp
    backends/imgui_impl_opengl2.h backends/imgui_impl_opengl2.cpp
)
list(TRANSFORM SPONGE_IMGUI_FILES PREPEND ${imgui_SOURCE_DIR}/)
sponge_vendor_copy(imgui ${SPONGE_IMGUI_FILES})

add_library(imgui STATIC
    ${SPONGE_VENDOR_DIR}/imgui/imgui.cpp
    ${SPONGE_VENDOR_DIR}/imgui/imgui_draw.cpp
    ${SPONGE_VENDOR_DIR}/imgui/imgui_tables.cpp
    ${SPONGE_VENDOR_DIR}/imgui/imgui_widgets.cpp
    ${SPONGE_VENDOR_DIR}/imgui/imgui_impl_win32.cpp
    ${SPONGE_VENDOR_DIR}/imgui/imgui_impl_opengl2.cpp
)
target_include_directories(imgui PUBLIC ${SPONGE_VENDOR_DIR} ${SPONGE_VENDOR_DIR}/imgui)
target_compile_definitions(imgui PUBLIC IMGUI_DEFINE_MATH_OPERATORS)
target_link_libraries(imgui PUBLIC opengl32 dwmapi)

# nlohmann/json and stb_image (single headers)
sponge_vendor_download(https://github.com/nlohmann/json/releases/download/v${SPONGE_JSON_VERSION}/json.hpp nlohmann ${SPONGE_JSON_SHA256})
sponge_vendor_download(https://github.com/nlohmann/json/releases/download/v${SPONGE_JSON_VERSION}/json_fwd.hpp nlohmann ${SPONGE_JSON_FWD_SHA256})
sponge_vendor_download(https://raw.githubusercontent.com/nothings/stb/${SPONGE_STB_COMMIT}/stb_image.h stb ${SPONGE_STB_IMAGE_SHA256})

# JNI / JVMTI headers. No jvm.lib: JNI_GetCreatedJavaVMs is looked up in the game's jvm.dll at runtime.
if(SPONGE_JDK_DIR)
    set(SPONGE_JDK_ROOT ${SPONGE_JDK_DIR})
else()
    FetchContent_Declare(jdk
        URL      ${SPONGE_JDK_URL}
        URL_HASH SHA256=${SPONGE_JDK_SHA256}
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(jdk)
    set(SPONGE_JDK_ROOT ${jdk_SOURCE_DIR})
endif()
sponge_vendor_copy(jni
    ${SPONGE_JDK_ROOT}/include/jni.h
    ${SPONGE_JDK_ROOT}/include/jvmti.h
    ${SPONGE_JDK_ROOT}/include/win32/jni_md.h
)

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
# vendor/ only holds small third-party code that has no download (e.g. ImGuiRangeSlider), it may be absent
file(GLOB_RECURSE VENDOR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/*.c"
)

add_library(${PROJECT_NAME} SHARED ${PROJECT_SOURCES} ${VENDOR_SOURCES} ${MAPPINGS_HEADER})

target_precompile_headers(${PROJECT_NAME} PRIVATE src/pch.h)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor
    ${SPONGE_VENDOR_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${GENERATED_DIR}
)

# Warnings for our own code only; third-party code is compiled quietly
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8 /permissive- /MP)
    set_source_files_properties(${VENDOR_SOURCES} PROPERTIES COMPILE_OPTIONS "/W0")
    target_compile_options(imgui PRIVATE /W0 /utf-8)
    target_compile_options(minhook PRIVATE /W0)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
    set_source_files_properties(${VENDOR_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")
    target_compile_options(imgui PRIVATE -w)
    target_compile_options(minhook PRIVATE -w)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    minhook
    imgui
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
