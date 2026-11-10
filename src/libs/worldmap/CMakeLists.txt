STORM_SETUP(
    TARGET_NAME worldmap
    TYPE storm_module
    DEPENDENCIES battle_interface core geometry location renderer util
    TEST_DEPENDENCIES catch2 zlib
)