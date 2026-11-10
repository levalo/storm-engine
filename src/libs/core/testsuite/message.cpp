#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "message.h"

namespace
{
void resetVariadic(MESSAGE &message, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    message.ResetVA(format, args);
    va_end(args);
}
}

TEST_CASE("Messages round-trip pointer-sized values independently of uint64_t typedefs", "[message]")
{
    int object = 0;
    const auto pointer = reinterpret_cast<uintptr_t>(&object);
    const entid_t entity = 0xfedcba9876543210ULL;
    MESSAGE message;

    SECTION("Typed arguments")
    {
        message.Reset("pi", pointer, entity);
    }
    SECTION("Variadic arguments")
    {
        resetVariadic(message, "pi", pointer, entity);
    }
    SECTION("Setters")
    {
        message.Reset("pi");
        REQUIRE(message.Set(pointer));
        REQUIRE(message.SetEntity(entity));
        message.Move2Start();
    }

    CHECK(message.Pointer() == pointer);
    CHECK(message.EntityID() == entity);
}

TEST_CASE("Variadic messages obey integer and float promotions", "[message]")
{
    MESSAGE message;
    resetVariadic(message, "bwlf", uint8_t{0xfe}, uint16_t{0xfedc}, int32_t{-123}, 1.25f);
    CHECK(message.Byte() == 0xfe);
    CHECK(message.Word() == 0xfedc);
    CHECK(message.Long() == -123);
    CHECK(message.Float() == 1.25f);
}

TEST_CASE("Message format mismatches report details", "[message]")
{
    MESSAGE message;
    message.Reset("l", int32_t{1});

    CHECK_THROWS_WITH(message.String(), Catch::Contains("expected 's' at index 0, got 'l'"));
    CHECK(message.Long() == 1);
    CHECK_THROWS_WITH(message.Long(), Catch::Contains("Read past end of message"));
}
