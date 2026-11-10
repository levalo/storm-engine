#include <catch2/catch.hpp>

#include "../src/entity_manager.h"

TEST_CASE("Unknown entity diagnostics include the requested class name", "[entity]")
{
    EntityManager manager;
    CHECK_THROWS_WITH(manager.CreateEntity("unregistered_entity_regression", nullptr),
                      "invalid entity name: unregistered_entity_regression");
}
