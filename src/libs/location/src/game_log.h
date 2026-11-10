#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class GameLog
{
  public:
    void add(std::string_view text);
    int32_t count() const;
    const std::string &line(int32_t index) const;
    void clear();

  private:
    std::vector<std::string> lines;
};
