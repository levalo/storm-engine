#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "../src/ship_camera.h"

TEST_CASE("Ship camera render stages do not draw debug geometry", "[ship-camera]")
{
    SHIP_CAMERA camera;
    Entity &entity = camera;

    const bool on = GENERATE(false, true);
    const bool active = GENERATE(false, true);
    camera.SetOn(on);
    camera.SetActive(active);

    // Both sea and interface layers may dispatch realization before a ship is assigned.
    REQUIRE_NOTHROW(entity.ProcessStage(Entity::Stage::realize, 16));
    REQUIRE_NOTHROW(entity.ProcessStage(Entity::Stage::realize, 16));
    REQUIRE_NOTHROW(entity.ProcessStage(Entity::Stage::lost_render));
    REQUIRE_NOTHROW(entity.ProcessStage(Entity::Stage::restore_render));
}
