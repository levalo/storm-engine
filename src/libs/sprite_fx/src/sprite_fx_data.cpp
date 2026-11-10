#include "sprite_fx.h"

#include "string_compare.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <stdexcept>

namespace storm::sprite_fx
{
namespace
{
std::string trim(std::string text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

std::string read(INIFILE &ini, const char *section, const char *key)
{
    char buffer[4096];
    ini.ReadString(section, key, buffer, sizeof(buffer), "");
    const std::string text(buffer);
    return trim(text.substr(0, text.find(';')));
}

std::vector<std::string> split(const std::string &text)
{
    std::vector<std::string> result;
    if (text.empty())
        return result;
    size_t start = 0;
    do
    {
        const auto end = text.find(',', start);
        auto item = trim(text.substr(start, end == std::string::npos ? end : end - start));
        if (item.empty())
            throw std::runtime_error("empty texture/layer in list");
        result.push_back(std::move(item));
        if (end == std::string::npos)
            break;
        start = end + 1;
    } while (true);
    return result;
}

auto find(const Definitions &definitions, const std::string &name)
{
    const auto it = std::find_if(definitions.begin(), definitions.end(),
                                 [&](const auto &entry) { return storm::iEquals(entry.first, name); });
    if (it == definitions.end())
        throw std::runtime_error("unknown effect '" + name + "'");
    return it;
}

float randomUnit()
{
    return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
}
} // namespace

Definitions load(INIFILE &ini)
{
    Definitions result;
    char section[512];
    for (bool more = ini.GetSectionName(section, sizeof(section)); more;
         more = ini.GetSectionNameNext(section, sizeof(section)))
    {
        if (!section[0])
            continue;
        Definition d;
        const auto number = [&](const char *key, double fallback)
        {
            const auto text = read(ini, section, key);
            if (text.empty())
                return fallback;
            size_t end = 0;
            const double value = std::stod(text, &end);
            if (end != text.size() || !std::isfinite(value))
                throw std::runtime_error(std::string(section) + ": invalid " + key);
            return value;
        };
        const auto integer = [&](const char *key, int fallback)
        {
            const double value = number(key, fallback);
            if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max() ||
                std::trunc(value) != value)
                throw std::runtime_error(std::string(section) + ": invalid integer " + key);
            return static_cast<int>(value);
        };
        const auto scalar = [&](const char *key, float fallback)
        {
            const double value = number(key, fallback);
            if (std::abs(value) > std::numeric_limits<float>::max())
                throw std::runtime_error(std::string(section) + ": out of range " + key);
            return static_cast<float>(value);
        };
        d.layers = split(read(ini, section, "layers"));
        d.offset = CVECTOR(scalar("offsetX", 0), scalar("offsetY", 0), scalar("offsetZ", 0));
        d.delay = number("delay", 0);
        if (d.delay < 0)
            throw std::runtime_error(std::string(section) + ": negative delay");
        if (d.layers.empty())
        {
            auto textures = read(ini, section, "textures");
            if (textures.empty())
                textures = read(ini, section, "texture");
            d.textures = split(textures);
            d.atlasX = integer("atlasX", 1);
            d.atlasY = integer("atlasY", 1);
            const double capacity = static_cast<double>(d.atlasX) * d.atlasY * d.textures.size();
            if (d.textures.empty() || d.atlasX <= 0 || d.atlasY <= 0 ||
                capacity > std::numeric_limits<int>::max())
                throw std::runtime_error(std::string(section) + ": invalid textures/atlas dimensions");
            d.frames = integer("frames", static_cast<int>(capacity));
            d.frameTime = number("frameTime", 0.04);
            d.fadeIn = number("fadeIn", 0);
            d.fadeOut = number("fadeOut", 0);
            d.loop = integer("loop", 0) != 0;
            d.flat = integer("flat", 0) != 0;
            d.size = scalar("size", 1);
            d.sizeRand = scalar("sizeRand", 0);
            d.angleRand = integer("angleRand", 0) != 0;
            if (d.frames <= 0 || d.frames > capacity || d.frameTime <= 0 ||
                !std::isfinite(d.frames * d.frameTime) || d.fadeIn < 0 || d.fadeOut < 0 ||
                d.size <= 0 || d.sizeRand < 0 || d.sizeRand >= d.size)
                throw std::runtime_error(std::string(section) + ": invalid timing, frames or size");
            const auto channel = [&](const char *key)
            {
                const int value = integer(key, 255);
                if (value < 0 || value > 255)
                    throw std::runtime_error(std::string(section) + ": color outside 0..255");
                return static_cast<uint32_t>(value);
            };
            d.color = channel("colorA") << 24 | channel("colorR") << 16 |
                      channel("colorG") << 8 | channel("colorB");
            d.technique = read(ini, section, "technique");
            if (d.technique.empty())
                d.technique = integer("additive", 1) ? "sprite_fx_add" : "sprite_fx_alpha";
            if (integer("onTop", 0) &&
                (storm::iEquals(d.technique, "sprite_fx_add") || storm::iEquals(d.technique, "sprite_fx_alpha")))
                d.technique += "_top";
        }
        if (std::any_of(result.begin(), result.end(),
                        [&](const auto &entry) { return storm::iEquals(entry.first, section); }))
            throw std::runtime_error(std::string(section) + ": duplicate effect");
        result.emplace(section, std::move(d));
    }

    // Validate every graph before accepting any effects, including unused definitions.
    std::vector<std::string> path;
    std::function<void(const std::string &)> validate = [&](const std::string &name)
    {
        const auto it = find(result, name);
        if (path.size() >= 8 || std::find(path.begin(), path.end(), it->first) != path.end())
            throw std::runtime_error("cyclic or more than 8 nested layers at '" + name + "'");
        path.push_back(it->first);
        for (const auto &layer : it->second.layers)
            validate(layer);
        path.pop_back();
    };
    for (const auto &[name, definition] : result)
        validate(name);
    return result;
}

Frame sample(const Definition &d, double elapsed)
{
    Frame result;
    if (elapsed < 0)
        return result;
    const double duration = d.frames * d.frameTime;
    if (!d.loop && elapsed >= duration)
    {
        result.finished = true;
        return result;
    }
    const double time = d.loop ? std::fmod(elapsed, duration) : elapsed;
    const int index = std::min(d.frames - 1, static_cast<int>(time / d.frameTime));
    const int cells = d.atlasX * d.atlasY;
    result.visible = true;
    result.texture = static_cast<size_t>(index / cells);
    result.cell = index % cells;
    double opacity = d.fadeIn > 0 ? std::min(1.0, elapsed / d.fadeIn) : 1;
    if (!d.loop)
    {
        const double fadeOut = d.fadeOut > 0 ? d.fadeOut : duration * 0.3;
        opacity = std::min(opacity, (duration - elapsed) / fadeOut);
    }
    result.opacity = static_cast<float>(std::clamp(opacity, 0.0, 1.0));
    return result;
}

std::vector<Instance> expand(const Definitions &definitions, const std::string &name,
                             const CVECTOR &position, float scale)
{
    if (!std::isfinite(scale) || scale < 0 || !std::isfinite(position.x) ||
        !std::isfinite(position.y) || !std::isfinite(position.z))
        throw std::runtime_error("non-finite position or invalid scale");
    if (scale == 0)
        scale = 1;
    std::vector<Instance> result;
    std::function<void(const std::string &, CVECTOR, double, size_t)> add =
        [&](const std::string &effect, CVECTOR pos, double delay, size_t depth)
    {
        if (depth >= 8)
            throw std::runtime_error("cyclic or more than 8 nested layers at '" + effect + "'");
        const auto &d = find(definitions, effect)->second;
        pos += d.offset;
        delay += d.delay;
        if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z) || !std::isfinite(delay))
            throw std::runtime_error("position or delay overflow in '" + effect + "'");
        if (!d.layers.empty())
        {
            for (const auto &layer : d.layers)
                add(layer, pos, delay, depth + 1);
        }
        else
        {
            const float size = (d.size + (randomUnit() * 2 - 1) * d.sizeRand) * scale;
            if (!std::isfinite(size) || size <= 0)
                throw std::runtime_error("size overflow in '" + effect + "'");
            result.push_back({&d, pos, size, d.angleRand ? randomUnit() * 6.283185307f : 0, -delay});
        }
    };
    add(name, position, 0, 0);
    return result;
}

std::array<Vertex, 4> quad(const Instance &instance, const Frame &frame, const CMatrix &view)
{
    const auto &d = *instance.definition;
    CMatrix camera = view;
    camera.Transposition();
    const CVECTOR right = d.flat ? CVECTOR(1.f, 0.f, 0.f) : camera.Vx();
    const CVECTOR up = d.flat ? CVECTOR(0.f, 0.f, 1.f) : camera.Vy();
    const float sn = std::sin(instance.angle), cs = std::cos(instance.angle);
    const CVECTOR x = (right * cs + up * sn) * (instance.size * 0.5f);
    const CVECTOR y = (up * cs - right * sn) * (instance.size * 0.5f);
    const float u = static_cast<float>(frame.cell % d.atlasX) / d.atlasX;
    const float v = static_cast<float>(frame.cell / d.atlasX) / d.atlasY;
    const float du = 1.f / d.atlasX, dv = 1.f / d.atlasY;
    const uint32_t color = (d.color & 0x00ffffff) |
                           (static_cast<uint32_t>((d.color >> 24) * frame.opacity) << 24);
    return {{{instance.position - x + y, color, u, v},
             {instance.position - x - y, color, u, v + dv},
             {instance.position + x + y, color, u + du, v},
             {instance.position + x - y, color, u + du, v + dv}}};
}
} // namespace storm::sprite_fx
