#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "../src/ship.h"
#include "message.h"
#include "shared/messages.h"

namespace
{
class TestCodec final : public VSTRING_CODEC
{
  public:
    uint32_t GetNum() override { return 0; }
    uint32_t Convert(const char *) override { return 0; }
    uint32_t Convert(const char *, int32_t) override { return 0; }
    const char *Convert(uint32_t) override { return ""; }
    void VariableChanged() override {}
};

class PreviewShip final : public SHIP
{
  public:
    void SetACharacter(ATTRIBUTES *character) override
    {
        VAI_OBJBASE::SetACharacter(character);
        ++assignments;
    }

    int assignments = 0;
};
}

TEST_CASE("Ship preview accepts a character without mounting", "[ship][preview]")
{
    TestCodec codec;
    ATTRIBUTES character(codec);
    PreviewShip ship;
    CHECK(ship.GetACharacter() == nullptr);

    MESSAGE message;
    message.Reset("la", int32_t{MSG_SHIP_SET_CHAR}, &character);
    ship.ProcessMessage(message);
    CHECK(ship.assignments == 1);
    CHECK(ship.GetACharacter() == &character);

    message.Reset("la", int32_t{MSG_SHIP_SET_CHAR}, static_cast<ATTRIBUTES *>(nullptr));
    ship.ProcessMessage(message);
    CHECK(ship.assignments == 2);
    CHECK(ship.GetACharacter() == nullptr);
}
