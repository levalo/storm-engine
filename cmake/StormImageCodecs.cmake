include_guard(GLOBAL)
include(FetchContent)

FetchContent_Declare(storm_stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 4e9b368bfc071e97206ea5c6adba68dd0cbf8897
)
FetchContent_Declare(storm_stb_resize
    GIT_REPOSITORY https://github.com/nothings/stb_image_resize.git
    GIT_TAG 703100c5f8a0b75b4861e401db567f1d82d545b8
)
FetchContent_MakeAvailable(storm_stb storm_stb_resize)
add_library(storm-image-codecs INTERFACE)
target_include_directories(storm-image-codecs SYSTEM INTERFACE "${storm_stb_SOURCE_DIR}" "${storm_stb_resize_SOURCE_DIR}")
