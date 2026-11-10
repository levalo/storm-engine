#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "../src/cannon_fire_input.h"

TEST_CASE("Deck cannon fire uses one mapped press and release", "[cannon-fire]")
{
    CannonFireInput input;
    CHECK_FALSE(input.Update(CST_INACTIVE, true, false));
    CHECK_FALSE(input.Update(CST_ACTIVATED, true, false));
    CHECK_FALSE(input.Update(CST_ACTIVE, true, false));
    CHECK(input.Update(CST_INACTIVATED, true, false));
    CHECK_FALSE(input.Update(CST_INACTIVATED, true, false));
    CHECK_FALSE(input.Update(CST_INACTIVE, true, false));
    CHECK_FALSE(input.Update(CST_ACTIVATED, true, false));
    CHECK(input.Update(CST_INACTIVATED, true, false));
}

TEST_CASE("Script press fire does not also fire on release", "[cannon-fire]")
{
    CannonFireInput input;
    const bool requestedOnPress = GENERATE(false, true);
    CHECK_FALSE(input.Update(CST_ACTIVATED, true, requestedOnPress));
    CHECK_FALSE(input.Update(CST_ACTIVE, true, !requestedOnPress));
    CHECK_FALSE(input.Update(CST_INACTIVATED, true, false));
    CHECK_FALSE(input.Update(CST_ACTIVATED, true, false));
    CHECK(input.Update(CST_INACTIVATED, true, false));
}

TEST_CASE("Disabling deck firing cancels a held shot", "[cannon-fire]")
{
    CannonFireInput input;
    const auto disabledState = GENERATE(CST_ACTIVATED, CST_ACTIVE, CST_INACTIVATED);
    CHECK_FALSE(input.Update(CST_ACTIVATED, true, false));
    CHECK_FALSE(input.Update(disabledState, false, false));
    CHECK_FALSE(input.Update(CST_INACTIVATED, true, false));
    CHECK_FALSE(input.Update(CST_ACTIVATED, true, false));
    CHECK(input.Update(CST_INACTIVATED, true, false));
}

TEST_CASE("Entering deck view with fire held does not arm a shot", "[cannon-fire]")
{
    CannonFireInput input;
    CHECK_FALSE(input.Update(CST_ACTIVATED, false, true));
    CHECK_FALSE(input.Update(CST_ACTIVE, true, false));
    CHECK_FALSE(input.Update(CST_INACTIVATED, true, false));
}

TEST_CASE("Losing the mapped control cancels a pending shot", "[cannon-fire]")
{
    CannonFireInput input;
    CHECK_FALSE(input.Update(CST_ACTIVATED, true, false));
    CHECK_FALSE(input.Update(CST_INACTIVE, true, false));
    CHECK_FALSE(input.Update(CST_INACTIVATED, true, false));
}
