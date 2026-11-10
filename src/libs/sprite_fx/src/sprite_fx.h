#pragma once

#include "dx9render.h"
#include "v_file_service.h"

#include <array>
#include <map>
#include <string>
#include <vector>

namespace storm::sprite_fx
{
struct Definition
{
    std::vector<std::string> textures;
    std::vector<std::string> layers;
    int atlasX = 1;
    int atlasY = 1;
    int frames = 1;
    double frameTime = 0.04;
    double delay = 0;
    double fadeIn = 0;
    double fadeOut = 0;
    bool loop = false;
    bool flat = false;
    float size = 1;
    float sizeRand = 0;
    bool angleRand = false;
    CVECTOR offset = CVECTOR(0.f, 0.f, 0.f);
    uint32_t color = 0xffffffff;
    std::string technique;
};

using Definitions = std::map<std::string, Definition>;
Definitions load(INIFILE &ini);

struct Frame
{
    bool visible = false;
    bool finished = false;
    size_t texture = 0;
    int cell = 0;
    float opacity = 0;
};

Frame sample(const Definition &definition, double elapsed);

struct Instance
{
    const Definition *definition;
    CVECTOR position;
    float size;
    float angle;
    double elapsed;
};

std::vector<Instance> expand(const Definitions &definitions, const std::string &name,
                             const CVECTOR &position, float scale);

struct Vertex
{
    CVECTOR position;
    uint32_t color;
    float u, v;
};

std::array<Vertex, 4> quad(const Instance &instance, const Frame &frame, const CMatrix &view);
} // namespace storm::sprite_fx

class SPRITE_FX : public Entity
{
  public:
    ~SPRITE_FX() override;
    bool Init() override;
    void ProcessStage(Stage stage, uint32_t delta) override;
    uint64_t ProcessMessage(MESSAGE &message) override;

  private:
    VDX9RENDER *renderer_ = nullptr;
    storm::sprite_fx::Definitions definitions_;
    std::map<std::string, int32_t> textures_;
    std::vector<storm::sprite_fx::Instance> instances_;
};
