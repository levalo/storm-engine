#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "../src/world_map.h"
#include "string_compare.hpp"
#include "../../core/src/string_codec.h"

namespace
{
class MapCodec : public STRING_CODEC
{
  public:
    void VariableChanged() override {}
};
}

TEST_CASE("World-map encounter updates walk copied attribute parents safely", "[worldmap][attributes]")
{
    MapCodec codec;
    ATTRIBUTES attributes(codec);
    auto *destination = attributes.CreateSubAClass(&attributes, "encounters.group.encdata");
    {
        ATTRIBUTES generated(codec);
        generated.CreateSubAClass(&generated, "ships.player")->SetAttributeUseDword("index", 7);
        *destination = generated.Copy();
    }

    WorldMap map;
    map.AttributesPointer = &attributes;
    auto *index = destination->FindAClass(destination, "ships.player.index");
    REQUIRE(index);
    const auto *parent = index;
    for (int i = 0; i < 6; ++i)
    {
        REQUIRE(parent);
        parent = parent->GetParent();
    }
    REQUIRE(parent == &attributes);
    for (int i = 0; i < 100; ++i)
    {
        index->SetValue(std::to_string(i));
        CHECK(map.AttributeChanged(index) == 0);
    }
}
