#include "game_log.h"

#include <limits>
#include <stdexcept>
#include <utility>

namespace
{
bool isColorMarker(char value)
{
    return value == '1' || value == '2' || value == '6';
}
}

void GameLog::add(std::string_view text)
{
    if (lines.size() >= static_cast<size_t>(std::numeric_limits<int32_t>::max()))
        throw std::length_error("GameLogAdd: journal exceeds the script integer range");
    std::string cleaned;
    cleaned.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i)
    {
        // Scripts use printable markers; rendered text may already contain control bytes.
        if (text[i] == '\\' && i + 1 < text.size() && isColorMarker(text[i + 1]))
        {
            ++i;
            continue;
        }
        if (text[i] == '\x01' || text[i] == '\x02' || text[i] == '\x06')
            continue;
        cleaned.push_back(text[i]);
    }
    lines.push_back(std::move(cleaned));
}

int32_t GameLog::count() const
{
    return static_cast<int32_t>(lines.size());
}

const std::string &GameLog::line(int32_t index) const
{
    if (index < 0 || static_cast<size_t>(index) >= lines.size())
        throw std::out_of_range("GameLogGetLine: index outside the journal");
    return lines[static_cast<size_t>(index)];
}

void GameLog::clear()
{
    lines.clear();
}
