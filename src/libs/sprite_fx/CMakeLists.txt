STORM_SETUP(
    TARGET_NAME sprite_fx
    TYPE storm_module
    DEPENDENCIES core renderer
    TEST_DEPENDENCIES catch2 zlib
)

target_compile_definitions(sprite_fx-test PRIVATE
    STORM_SPRITE_FX_TECHNIQUE_FILE="${PROJECT_SOURCE_DIR}/src/techniques/particles/sprite_fx.fx"
)
