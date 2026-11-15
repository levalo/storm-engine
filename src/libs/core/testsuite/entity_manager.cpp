#include <catch2/catch.hpp>

#include "../src/entity_manager.h"
#include "vma.hpp"

namespace
{
class EntityManagerTestEntity final : public Entity
{
  public:
    bool Init() override { return true; }
    void ProcessStage(Stage, uint32_t) override {}
};

CREATE_CLASS(EntityManagerTestEntity)
}

TEST_CASE("Unknown entity diagnostics include the requested class name", "[entity]")
{
    EntityManager manager;
    CHECK_THROWS_WITH(manager.CreateEntity("unregistered_entity_regression", nullptr),
                      "invalid entity name: unregistered_entity_regression");
}

TEST_CASE("Clearing entities does not revive stale script references", "[entity]")
{
    EntityManagerTestEntityvmaci.SetHash(MakeHashValue("EntityManagerTestEntity"));
    EntityManager manager;

    const auto oldId = manager.CreateEntity("EntityManagerTestEntity");
    REQUIRE(manager.IsEntityValid(oldId));
    manager.EraseAll();
    REQUIRE_FALSE(manager.IsEntityValid(oldId));

    const auto newId = manager.CreateEntity("EntityManagerTestEntity");
    CHECK(newId != oldId);
    CHECK_FALSE(manager.IsEntityValid(oldId));
    CHECK(manager.GetEntityPointer(oldId) == nullptr);
    CHECK(manager.IsEntityValid(newId));
    CHECK(manager.GetEntityId("EntityManagerTestEntity") == newId);

    manager.EraseEntity(oldId);
    CHECK(manager.IsEntityValid(newId));
    manager.EraseAll();
}
