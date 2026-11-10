include_guard(GLOBAL)

add_library(storm-simd INTERFACE)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64|ARM64)$" OR
   CMAKE_OSX_ARCHITECTURES MATCHES "(^|;)arm64(;|$)")
    include(FetchContent)
    FetchContent_Declare(sse2neon
        GIT_REPOSITORY https://github.com/DLTcollab/sse2neon.git
        GIT_TAG 3cf69760cc6fdc45a5d70f0d42a8f079489f9867
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(sse2neon)
    target_include_directories(storm-simd SYSTEM INTERFACE "${sse2neon_SOURCE_DIR}")
    target_compile_definitions(storm-simd INTERFACE SSE2NEON_PRECISE_SQRT=1)
endif()
