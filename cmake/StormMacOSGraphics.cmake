include_guard(GLOBAL)
include(ExternalProject)

if(CMAKE_CROSSCOMPILING OR
   (CMAKE_OSX_ARCHITECTURES AND NOT CMAKE_OSX_ARCHITECTURES STREQUAL CMAKE_HOST_SYSTEM_PROCESSOR))
    message(FATAL_ERROR "The DXVK graphics check requires a native, single-architecture macOS build.")
endif()

find_package(SDL2 CONFIG REQUIRED)
find_program(STORM_MESON meson REQUIRED)
find_program(STORM_NINJA ninja REQUIRED)
find_program(STORM_GLSLANG NAMES glslang glslangValidator REQUIRED)

set(STORM_DXVK_SOURCE_DIR "${CMAKE_BINARY_DIR}/_deps/dxvk-src" CACHE PATH "Pinned macOS DXVK source directory")
set(STORM_DXVK_BINARY_DIR "${CMAKE_BINARY_DIR}/_deps/dxvk-build" CACHE PATH "Native macOS DXVK build directory")
set(STORM_DXVK_LIBRARY "${STORM_DXVK_BINARY_DIR}/src/d3d9/libdxvk_d3d9.dylib")

# This revision includes ARM64, Metal portability, and macOS loader fixes absent from the Linux backend.
ExternalProject_Add(storm-dxvk
    GIT_REPOSITORY https://github.com/generalsx-project/dxvk.git
    GIT_TAG 870371520577d3781690f167ec33c45a0f17fd43
    GIT_SHALLOW FALSE
    UPDATE_DISCONNECTED TRUE
    SOURCE_DIR "${STORM_DXVK_SOURCE_DIR}"
    BINARY_DIR "${STORM_DXVK_BINARY_DIR}"
    CONFIGURE_COMMAND "${CMAKE_COMMAND}" -E env
        "CC=${CMAKE_C_COMPILER}" "CXX=${CMAKE_CXX_COMPILER}"
        "${STORM_MESON}" setup <BINARY_DIR> <SOURCE_DIR>
        --buildtype=release -Denable_d3d8=false -Denable_d3d10=false
        -Denable_d3d11=false -Denable_dxgi=false
    BUILD_COMMAND "${STORM_NINJA}" -C <BINARY_DIR> -j 4
    BUILD_BYPRODUCTS "${STORM_DXVK_LIBRARY}"
    INSTALL_COMMAND ""
)

# ExternalProject downloads at build time; CMake requires imported include directories to exist now.
file(MAKE_DIRECTORY
    "${STORM_DXVK_SOURCE_DIR}/include/native/directx"
    "${STORM_DXVK_SOURCE_DIR}/include/native/windows"
)
add_library(storm-native-d3d9 SHARED IMPORTED GLOBAL)
set_target_properties(storm-native-d3d9 PROPERTIES
    IMPORTED_LOCATION "${STORM_DXVK_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES
        "${STORM_DXVK_SOURCE_DIR}/include/native/directx;${STORM_DXVK_SOURCE_DIR}/include/native/windows"
)
add_dependencies(storm-native-d3d9 storm-dxvk)
