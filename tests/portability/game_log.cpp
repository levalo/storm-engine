#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "game_log.h"

#include <limits>
#include <stdexcept>

TEST_CASE("Game journal owns its entries in chronological order", "[game-log]")
{
    GameLog log;
    CHECK(log.count() == 0);
    std::string text = "01 Jan 1665, 09:05 - First entry";
    log.add(text);
    text.assign("changed");
    log.add("Second entry");
    log.add("Second entry");
    log.add("");
    CHECK(log.count() == 4);
    CHECK(log.line(0) == "01 Jan 1665, 09:05 - First entry");
    CHECK(log.line(1) == "Second entry");
    CHECK(log.line(2) == "Second entry");
    CHECK(log.line(3).empty());
}

TEST_CASE("Game journal removes the mod's inline color markers without changing text", "[game-log]")
{
    GameLog log;
    log.add("\\6Rank \\2" "12\\1!");
    log.add("\x06Rank \x02" "12\x01!");
    log.add("01 Jan - +1 234\\1 gold");
    log.add("plain\\path\\n\\t\\");
    const std::string utf8 = "\xd0\x96\xd1\x83\xd1\x80\xd0\xbd\xd0\xb0\xd0\xbb";
    log.add("\\1" + utf8 + "\\2!");
    log.add("\\1\\2\\6");
    CHECK(log.line(0) == "Rank 12!");
    CHECK(log.line(1) == "Rank 12!");
    CHECK(log.line(2) == "01 Jan - +1 234 gold");
    CHECK(log.line(3) == "plain\\path\\n\\t\\");
    CHECK(log.line(4) == utf8 + "!");
    CHECK(log.line(5).empty());
}

TEST_CASE("Game journal explicitly rejects out-of-range indices", "[game-log]")
{
    GameLog log;
    CHECK_THROWS_AS(log.line(0), std::out_of_range);
    log.add("one");
    CHECK_THROWS_AS(log.line(-1), std::out_of_range);
    CHECK_THROWS_AS(log.line(1), std::out_of_range);
    CHECK_THROWS_AS(log.line(std::numeric_limits<int32_t>::max()), std::out_of_range);
}

TEST_CASE("Game journal retains history until explicitly cleared", "[game-log]")
{
    GameLog log;
    for (int i = 0; i < 10000; ++i)
        log.add(std::to_string(i));
    CHECK(log.count() == 10000);
    CHECK(log.line(0) == "0");
    CHECK(log.line(9999) == "9999");
    log.clear();
    CHECK(log.count() == 0);
    CHECK_THROWS_AS(log.line(0), std::out_of_range);
    log.clear();
    log.add("new session");
    CHECK(log.count() == 1);
    CHECK(log.line(0) == "new session");
}
