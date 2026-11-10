include(FetchContent)
include(StormMacOSGraphics)

if(STORM_ENABLE_CRASH_REPORTS OR STORM_ENABLE_STEAM)
    message(FATAL_ERROR "The experimental macOS port currently requires crash reports and Steam integration to be disabled.")
endif()

set(STORM_FMOD_ROOT "${CMAKE_SOURCE_DIR}/FMOD" CACHE PATH "Path to the licensed macOS FMOD Core SDK")
find_path(STORM_FMOD_INCLUDE_DIR fmod.hpp PATHS "${STORM_FMOD_ROOT}/api/core/inc" NO_DEFAULT_PATH REQUIRED)
find_library(STORM_FMOD_LIBRARY NAMES fmod PATHS "${STORM_FMOD_ROOT}/api/core/lib" NO_DEFAULT_PATH REQUIRED)
add_library(fmod SHARED IMPORTED GLOBAL)
set_target_properties(fmod PROPERTIES
    IMPORTED_LOCATION "${STORM_FMOD_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${STORM_FMOD_INCLUDE_DIR}"
)

set(SDL2_LIBRARIES SDL2::SDL2)
set(NATIVE_D3D9_LIBS storm-native-d3d9)
add_library(directx INTERFACE)
target_link_libraries(directx INTERFACE storm-native-d3d9)
include_directories(
    "${STORM_DXVK_SOURCE_DIR}/include/native/directx"
    "${STORM_DXVK_SOURCE_DIR}/include/native/windows"
)

find_package(ZLIB REQUIRED)
add_library(zlib ALIAS ZLIB::ZLIB)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPDLOG_FMT_EXTERNAL ON CACHE BOOL "" FORCE)
set(MI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(MI_BUILD_STATIC OFF CACHE BOOL "" FORCE)
set(MI_BUILD_OBJECT OFF CACHE BOOL "" FORCE)
set(MI_OVERRIDE OFF CACHE BOOL "" FORCE)
set(SENTRY_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SENTRY_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SENTRY_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SENTRY_BACKEND none CACHE STRING "" FORCE)
set(SENTRY_TRANSPORT none CACHE STRING "" FORCE)

FetchContent_Declare(fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt.git
    GIT_TAG 8.1.1 GIT_SHALLOW TRUE)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.9.2 GIT_SHALLOW TRUE)
FetchContent_Declare(mimalloc
    GIT_REPOSITORY https://github.com/microsoft/mimalloc.git
    GIT_TAG v2.0.3 GIT_SHALLOW TRUE)
FetchContent_Declare(fast_float
    GIT_REPOSITORY https://github.com/fastfloat/fast_float.git
    GIT_TAG v3.4.0 GIT_SHALLOW TRUE)
FetchContent_Declare(sentry
    GIT_REPOSITORY https://github.com/getsentry/sentry-native.git
    GIT_TAG 0.6.5 GIT_SHALLOW TRUE
    GIT_SUBMODULES "")
FetchContent_Declare(catch2_headers
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v2.13.7 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(fmt spdlog mimalloc fast_float sentry catch2_headers)
add_library(sentry-native ALIAS sentry)
add_library(catch2 ALIAS Catch2)

find_package(Git REQUIRED)
execute_process(COMMAND "${GIT_EXECUTABLE}" describe --always --dirty
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    RESULT_VARIABLE revision_result OUTPUT_VARIABLE revision OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT revision_result EQUAL 0)
    message(FATAL_ERROR "Unable to determine the engine build revision.")
endif()
file(WRITE "${STORM_WATERMARK_FILE}" "#pragma once\n#define STORM_BUILD_WATERMARK ${revision}\n")
