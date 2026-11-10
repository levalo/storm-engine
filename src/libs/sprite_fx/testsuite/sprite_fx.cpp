#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "../src/sprite_fx.h"
#include "message.h"
#include "shared/messages.h"

#include <chrono>
#include <filesystem>
#include <limits>

namespace
{
class Config
{
  public:
    Config()
    {
        path = std::filesystem::temp_directory_path() /
               ("storm-sprite-fx-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".ini");
        ini = fio->CreateIniFile(path.string().c_str(), true);
        REQUIRE(ini);
    }
    ~Config()
    {
        ini.reset();
        std::filesystem::remove(path);
    }
    void set(const char *section, const char *key, const char *value) { ini->WriteString(section, key, value); }
    storm::sprite_fx::Definitions load() { return storm::sprite_fx::load(*ini); }
    std::filesystem::path path;
    std::unique_ptr<INIFILE> ini;
};
} // namespace

TEST_CASE("Sprite effects load atlas sequences and render defaults", "[sprite-fx]")
{
    Config c;
    c.set("fire", "textures", " a.dds, b.dds ");
    c.set("fire", "atlasX", "2");
    c.set("fire", "atlasY", "2");
    c.set("fire", "frameTime", "0.125");
    c.set("fire", "onTop", "1");
    c.set("smoke", "texture", "smoke.png");
    c.set("smoke", "additive", "0");
    c.set("smoke", "colorA", "128");
    c.set("smoke", "technique", "sprite_fx_glow");
    c.set("overlay", "texture", "smoke.png");
    c.set("overlay", "onTop", "1");
    c.set("overlay", "technique", "sprite_fx_alpha");
    const auto defs = c.load();
    const auto &fire = defs.at("fire");
    CHECK(fire.frames == 8);
    CHECK(fire.textures == std::vector<std::string>{"a.dds", "b.dds"});
    CHECK(fire.technique == "sprite_fx_add_top");
    CHECK(defs.at("smoke").technique == "sprite_fx_glow");
    CHECK(defs.at("smoke").color == 0x80ffffff);
    CHECK(defs.at("overlay").technique == "sprite_fx_alpha_top");
    const auto first = storm::sprite_fx::sample(fire, 0);
    CHECK(first.visible);
    CHECK(first.texture == 0);
    CHECK(first.cell == 0);
    const auto next = storm::sprite_fx::sample(fire, 0.5);
    CHECK(next.texture == 1);
    CHECK(next.cell == 0);
    CHECK(storm::sprite_fx::sample(fire, 0.875).cell == 3);
    CHECK(storm::sprite_fx::sample(fire, 1).finished);
    CHECK_FALSE(storm::sprite_fx::sample(fire, -0.01).visible);
}

TEST_CASE("Sprite effects expand nested layers atomically with delays and offsets", "[sprite-fx]")
{
    Config c;
    c.set("explosion", "layers", "flash, group");
    c.set("explosion", "offsetY", "3");
    c.set("explosion", "delay", "0.125");
    c.set("group", "layers", "smoke");
    c.set("group", "offsetX", "4");
    c.set("group", "delay", "0.25");
    c.set("flash", "texture", "flash.dds");
    c.set("smoke", "texture", "smoke.dds");
    c.set("smoke", "delay", "0.5");
    c.set("smoke", "size", "10");
    c.set("smoke", "sizeRand", "2");
    c.set("smoke", "angleRand", "1");
    const auto defs = c.load();
    const auto instances = storm::sprite_fx::expand(defs, "EXPLOSION", CVECTOR(1.f, 2.f, 3.f), 2);
    REQUIRE(instances.size() == 2);
    CHECK(instances[0].position.y == 5);
    CHECK(instances[0].elapsed == -0.125);
    CHECK(instances[1].position.x == 5);
    CHECK(instances[1].position.y == 5);
    CHECK(instances[1].position.z == 3);
    CHECK(instances[1].elapsed == -0.875);
    CHECK(instances[1].size >= 16);
    CHECK(instances[1].size <= 24);
    CHECK(instances[1].angle >= 0);
    CHECK(instances[1].angle <= 6.283186f);
    CHECK(storm::sprite_fx::expand(defs, "flash", CVECTOR(0.f, 0.f, 0.f), 0)[0].size == 1);
    CHECK_THROWS(storm::sprite_fx::expand(defs, "missing", CVECTOR(0.f, 0.f, 0.f), 1));
    CHECK_THROWS(storm::sprite_fx::expand(defs, "flash", CVECTOR(0.f, 0.f, 0.f), -1));
    CHECK_THROWS(storm::sprite_fx::expand(defs, "flash", CVECTOR(0.f, 0.f, 0.f),
                                         std::numeric_limits<float>::infinity()));
}

TEST_CASE("Sprite timing fades one-shots and loops without expiring", "[sprite-fx]")
{
    storm::sprite_fx::Definition d;
    d.frames = 8;
    d.atlasX = 4;
    d.atlasY = 2;
    d.frameTime = 0.125;
    d.fadeIn = 0.25;
    d.fadeOut = 0.25;
    CHECK(storm::sprite_fx::sample(d, 0).opacity == 0);
    CHECK(storm::sprite_fx::sample(d, 0.125).opacity == Approx(0.5));
    CHECK(storm::sprite_fx::sample(d, 0.5).opacity == 1);
    CHECK(storm::sprite_fx::sample(d, 0.875).opacity == Approx(0.5));
    CHECK(storm::sprite_fx::sample(d, 1).finished);
    d.fadeOut = 0;
    CHECK(storm::sprite_fx::sample(d, 0.85).opacity == Approx(0.5));
    d.loop = true;
    const auto loop = storm::sprite_fx::sample(d, 1000000.125);
    CHECK_FALSE(loop.finished);
    CHECK(loop.cell == 1);
    CHECK(loop.opacity == 1);
}

TEST_CASE("Sprite quads preserve atlas UVs, tint and world orientation", "[sprite-fx]")
{
    storm::sprite_fx::Definition d;
    d.atlasX = 4;
    d.atlasY = 2;
    d.frames = 8;
    d.color = 0x80aabbcc;
    storm::sprite_fx::Instance instance{&d, CVECTOR(10.f, 20.f, 30.f), 4, 0, 0};
    storm::sprite_fx::Frame frame{true, false, 0, 5, 0.5f};
    const CMatrix view;
    const auto billboard = storm::sprite_fx::quad(instance, frame, view);
    CHECK(billboard[0].position.x == 8);
    CHECK(billboard[0].position.y == 22);
    CHECK(billboard[0].position.z == 30);
    CHECK(billboard[0].u == Approx(0.25));
    CHECK(billboard[0].v == Approx(0.5));
    CHECK(billboard[3].u == Approx(0.5));
    CHECK(billboard[3].v == Approx(1));
    CHECK(billboard[0].color == 0x40aabbcc);
    d.flat = true;
    const auto flat = storm::sprite_fx::quad(instance, frame, view);
    CHECK(flat[0].position.x == 8);
    CHECK(flat[0].position.y == 20);
    CHECK(flat[0].position.z == 32);
    instance.angle = 1.570796327f;
    const auto rotated = storm::sprite_fx::quad(instance, frame, view);
    CHECK(rotated[0].position.x == Approx(8));
    CHECK(rotated[0].position.z == Approx(28));
}

TEST_CASE("Invalid sprite definitions fail explicitly", "[sprite-fx]")
{
    Config c;
    c.set("bad", "texture", "test.dds");
    const auto [key, value] = GENERATE(
        std::pair{"atlasX", "0"}, std::pair{"atlasY", "-1"}, std::pair{"frames", "2"},
        std::pair{"frameTime", "0"}, std::pair{"frameTime", "nan"}, std::pair{"frameTime", "junk"},
        std::pair{"frameTime", "1e308"}, std::pair{"size", "0"}, std::pair{"sizeRand", "1"},
        std::pair{"delay", "-1"}, std::pair{"fadeIn", "-1"}, std::pair{"colorA", "256"},
        std::pair{"atlasX", "1.5"}, std::pair{"textures", "a.dds,"});
    c.set("bad", key, value);
    if (std::string(value) == "1e308")
    {
        c.set("bad", "atlasX", "4");
        c.set("bad", "frames", "4");
    }
    CHECK_THROWS(c.load());
}

TEST_CASE("Sprite composite validation rejects cycles, missing layers and excessive nesting", "[sprite-fx]")
{
    Config c;
    SECTION("cycle")
    {
        c.set("a", "layers", "b");
        c.set("b", "layers", "A");
        CHECK_THROWS_WITH(c.load(), Catch::Contains("cyclic"));
    }
    SECTION("missing layer")
    {
        c.set("a", "layers", "missing");
        CHECK_THROWS_WITH(c.load(), Catch::Contains("unknown effect"));
    }
    SECTION("eight levels allowed, nine rejected")
    {
        for (int i = 0; i < 7; ++i)
            c.set(std::to_string(i).c_str(), "layers", std::to_string(i + 1).c_str());
        c.set("7", "texture", "test.dds");
        CHECK_NOTHROW(c.load());
        c.set("7", "layers", "8");
        c.set("8", "texture", "test.dds");
        CHECK_THROWS_WITH(c.load(), Catch::Contains("8 nested"));
    }
}

TEST_CASE("Sprite play message keeps the mod's numeric ID and format", "[sprite-fx]")
{
    MESSAGE message;
    message.Reset("lsffff", int32_t{MSG_SPRITEFX_PLAY}, std::string("fire"), 1.f, 2.f, 3.f, 0.f);
    CHECK(message.Long() == 30173);
    CHECK(message.String() == "fire");
    CHECK(message.Float() == 1);
    CHECK(message.Float() == 2);
    CHECK(message.Float() == 3);
    CHECK(message.Float() == 0);
}
