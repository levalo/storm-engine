#include "sprite_fx.h"

#include "core.h"
#include "message.h"
#include "shared/messages.h"
#include "vma.hpp"

#include <algorithm>
#include <stdexcept>

CREATE_CLASS(SPRITE_FX)

SPRITE_FX::~SPRITE_FX()
{
    for (const auto &[name, texture] : textures_)
        renderer_->TextureRelease(texture);
}

bool SPRITE_FX::Init()
{
    renderer_ = static_cast<VDX9RENDER *>(core.GetService("dx9render"));
    if (!renderer_)
    {
        core.Trace("SPRITE_FX: dx9render service unavailable");
        return false;
    }
    auto ini = fio->OpenIniFile("resource\\ini\\sprite_fx.ini");
    if (!ini)
    {
        core.Trace("SPRITE_FX: cannot open resource\\ini\\sprite_fx.ini");
        return false;
    }
    try
    {
        definitions_ = storm::sprite_fx::load(*ini);
    }
    catch (const std::exception &error)
    {
        core.Trace("SPRITE_FX: invalid resource\\ini\\sprite_fx.ini: %s", error.what());
        return false;
    }
    return true;
}

uint64_t SPRITE_FX::ProcessMessage(MESSAGE &message)
{
    const auto code = message.Long();
    if (code != MSG_SPRITEFX_PLAY)
    {
        core.Trace("SPRITE_FX: unsupported message %d", code);
        return 0;
    }
    const std::string name = message.String();
    CVECTOR position;
    position.x = message.Float();
    position.y = message.Float();
    position.z = message.Float();
    const float scale = message.Float();
    try
    {
        auto pending = storm::sprite_fx::expand(definitions_, name, position, scale);
        for (const auto &instance : pending)
        {
            for (const auto &path : instance.definition->textures)
            {
                if (textures_.find(path) != textures_.end())
                    continue;
                const auto texture = renderer_->TextureCreate(path.c_str());
                if (texture < 0)
                    throw std::runtime_error("cannot load texture '" + path + "'");
                textures_.emplace(path, texture);
            }
        }
        instances_.insert(instances_.end(), pending.begin(), pending.end());
    }
    catch (const std::exception &error)
    {
        core.Trace("SPRITE_FX: cannot play '%s': %s", name.c_str(), error.what());
        return 0;
    }
    return 1;
}

void SPRITE_FX::ProcessStage(Stage stage, uint32_t delta)
{
    if (stage == Stage::execute)
    {
        for (auto &instance : instances_)
            instance.elapsed += delta * 0.001;
        instances_.erase(std::remove_if(instances_.begin(), instances_.end(), [](const auto &instance)
        {
            return storm::sprite_fx::sample(*instance.definition, instance.elapsed).finished;
        }), instances_.end());
    }
    else if (stage == Stage::realize && !instances_.empty())
    {
        CMatrix view, world, identity;
        renderer_->GetTransform(D3DTS_VIEW, view);
        renderer_->GetTransform(D3DTS_WORLD, world);
        renderer_->SetTransform(D3DTS_WORLD, identity);
        for (const auto &instance : instances_)
        {
            const auto &d = *instance.definition;
            const auto frame = storm::sprite_fx::sample(d, instance.elapsed);
            if (!frame.visible || frame.opacity <= 0)
                continue;
            const auto vertices = storm::sprite_fx::quad(instance, frame, view);
            renderer_->TextureSet(0, textures_.at(d.textures[frame.texture]));
            renderer_->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1,
                                       2, vertices.data(), sizeof(vertices[0]), d.technique.c_str());
        }
        renderer_->SetTransform(D3DTS_WORLD, world);
    }
}
