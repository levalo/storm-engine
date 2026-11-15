STORM_SETUP(
    TARGET_NAME ship
    TYPE storm_module
    DEPENDENCIES collide core geometry island location model sea sea_ai particles renderer
    TEST_DEPENDENCIES catch2 zlib
)