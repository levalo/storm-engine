include(FetchContent)
FetchContent_Declare(catch2_headers
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v2.13.7
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(catch2_headers)
include(StormImageCodecs)

add_library(storm-screenshot-writer STATIC "${PROJECT_SOURCE_DIR}/src/libs/renderer/src/screenshot.cpp")
target_compile_features(storm-screenshot-writer PUBLIC cxx_std_17)
target_include_directories(storm-screenshot-writer PUBLIC "${PROJECT_SOURCE_DIR}/src/libs/renderer/src")
target_link_libraries(storm-screenshot-writer PUBLIC storm-image-codecs)
add_executable(storm-screenshot-tests screenshot.cpp)
target_link_libraries(storm-screenshot-tests PRIVATE storm-screenshot-writer Catch2::Catch2)
add_test(NAME storm-screenshots COMMAND storm-screenshot-tests)

add_executable(storm-game-log-tests game_log.cpp "${PROJECT_SOURCE_DIR}/src/libs/location/src/game_log.cpp")
target_compile_features(storm-game-log-tests PRIVATE cxx_std_17)
target_include_directories(storm-game-log-tests PRIVATE "${PROJECT_SOURCE_DIR}/src/libs/location/src")
target_link_libraries(storm-game-log-tests PRIVATE Catch2::Catch2)
add_test(NAME storm-game-log COMMAND storm-game-log-tests)

add_executable(storm-portability-tests simd.cpp)
target_compile_features(storm-portability-tests PRIVATE cxx_std_17)
target_include_directories(storm-portability-tests PRIVATE
    "${PROJECT_SOURCE_DIR}/src/libs/math/include"
    "${PROJECT_SOURCE_DIR}/src/libs/sea/src"
)
target_link_libraries(storm-portability-tests PRIVATE storm-simd Catch2::Catch2)
add_test(NAME storm-portability COMMAND storm-portability-tests)

if(APPLE)
    add_library(storm-registration-fixture STATIC module_registration.cpp)
    add_executable(storm-module-link-tests module_registration_main.cpp)
    target_link_libraries(storm-module-link-tests PRIVATE storm-registration-fixture)
    storm_force_load_apple_modules(storm-module-link-tests storm-registration-fixture)
    add_test(NAME storm-module-registration COMMAND storm-module-link-tests)
endif()

option(STORM_BUILD_D3D9_SMOKE_TEST "Build the native macOS D3D9 presentation check" OFF)
if(STORM_BUILD_D3D9_SMOKE_TEST)
    if(NOT APPLE)
        message(FATAL_ERROR "The D3D9 smoke test currently supports macOS only.")
    endif()
    include(StormMacOSGraphics)
    add_executable(storm-d3d9-smoke d3d9_smoke.cpp "${PROJECT_SOURCE_DIR}/src/libs/renderer/src/screenshot_capture.cpp")
    target_compile_features(storm-d3d9-smoke PRIVATE cxx_std_17)
    target_link_libraries(storm-d3d9-smoke PRIVATE storm-native-d3d9 SDL2::SDL2 storm-screenshot-writer)
    set_property(TARGET storm-d3d9-smoke APPEND PROPERTY BUILD_RPATH "${STORM_DXVK_BINARY_DIR}/src/d3d9")
endif()
