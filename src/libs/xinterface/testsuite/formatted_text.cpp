#include "../src/nodes/xi_formt_text.h"
#include "../../renderer/src/s_device.h"

#include <catch2/catch.hpp>

namespace
{
class TextRenderer : public DX9RENDER
{
  public:
    int32_t StringWidth(const char *text, int32_t, float, int32_t) override
    {
        return static_cast<int32_t>(strlen(text));
    }
};

class FormattedText : public CXI_FORMATEDTEXT
{
  public:
    explicit FormattedText(VDX9RENDER &renderer, int width = 80)
    {
        m_rs = &renderer;
        m_fFontScale = 1.f;
        m_nCompareWidth = width;
    }

    using CXI_FORMATEDTEXT::GetLineNext;
};
} // namespace

TEST_CASE("Formatted text consumes color-only lines", "[xinterface][formatted-text]")
{
    TextRenderer renderer;
    FormattedText text(renderer);
    const auto source = GENERATE("<color=255,255,255,255>", "</color>",
                                 "<color=255,255,255,255></color>",
                                 "<color=255,255,255,255>\\nNext",
                                 "</color>\nNext");
    const char *input = source;
    char line[512];

    REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
    CHECK(input > source);
    CHECK(std::string(line).find('<') != std::string::npos);
    if (*input)
    {
        REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
        CHECK(std::string(line) == "Next");
    }
    CHECK_FALSE(text.GetLineNext(0, input, line, sizeof(line)));
}

TEST_CASE("Formatted text wraps words and preserves tags", "[xinterface][formatted-text]")
{
    TextRenderer renderer;
    FormattedText text(renderer, 5);
    const char *input = "<color=255,255,255,255>Hello world</color>";
    char line[512];

    REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
    CHECK(std::string(line) == "<color=255,255,255,255>Hello");
    CHECK(std::string(input) == "world</color>");
    REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
    CHECK(std::string(line) == "world</color>");
    CHECK_FALSE(text.GetLineNext(0, input, line, sizeof(line)));
}

TEST_CASE("Formatted text makes progress with narrow lines", "[xinterface][formatted-text]")
{
    TextRenderer renderer;
    FormattedText text(renderer, 0);
    const char *input = "<color=255,255,255,255> word</color>";
    char line[512];

    for (int count = 0; *input && count < 10; count++)
    {
        const auto previous = input;
        REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
        REQUIRE(input > previous);
    }
    CHECK(*input == '\0');
}

TEST_CASE("Formatted text respects raw buffer and UTF-8 boundaries", "[xinterface][formatted-text]")
{
    TextRenderer renderer;
    FormattedText text(renderer, 1000);
    const std::string source = GENERATE(std::string(511, 'a'), std::string(512, 'a'),
                                       std::string(490, 'a') + "<color=255,255,255,255>word</color>",
                                       std::string(510, 'a') + "\xD0\x91",
                                       std::string(509, 'a') + "\xD0\x91");
    const char *input = source.c_str();
    char line[512];
    std::string result;

    for (int count = 0; *input && count < 10; count++)
    {
        const auto previous = input;
        REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
        REQUIRE(input > previous);
        CHECK(strlen(line) < sizeof(line));
        CHECK(utf8::IsValidUtf8(line));
        result += line;
    }
    CHECK(*input == '\0');
    CHECK(result == source);
}

TEST_CASE("Formatted text preserves explicit blank lines", "[xinterface][formatted-text]")
{
    TextRenderer renderer;
    FormattedText text(renderer);
    const char *input = "First\\n\\nLast";
    char line[512];

    REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
    CHECK(std::string(line) == "First");
    REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
    CHECK(std::string(line) == " ");
    REQUIRE(text.GetLineNext(0, input, line, sizeof(line)));
    CHECK(std::string(line) == "Last");
    CHECK_FALSE(text.GetLineNext(0, input, line, sizeof(line)));
}
