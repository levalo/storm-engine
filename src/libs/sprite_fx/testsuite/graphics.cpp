#ifdef __APPLE__

#include "../src/sprite_fx.h"
#include "../../renderer/src/s_device.h"
#include "../../renderer/src/technique.h"

#include <SDL2/SDL.h>
#include <catch2/catch.hpp>
#include <memory>

namespace
{
template <typename T> struct ReleaseCom
{
    void operator()(T *value) const
    {
        if (value)
            value->Release();
    }
};

class SpriteRenderer : public DX9RENDER
{
  public:
    explicit SpriteRenderer(IDirect3DDevice9 &device) : device_(device) {}
    void *GetD3DDevice() override { return &device_; }
    uint32_t SetRenderState(uint32_t state, uint32_t value) override
    {
        return device_.SetRenderState(static_cast<D3DRENDERSTATETYPE>(state), value);
    }
    uint32_t GetRenderState(uint32_t state, uint32_t *value) override
    {
        return device_.GetRenderState(static_cast<D3DRENDERSTATETYPE>(state), value);
    }
    uint32_t SetTextureStageState(uint32_t stage, uint32_t state, uint32_t value) override
    {
        return device_.SetTextureStageState(stage, static_cast<D3DTEXTURESTAGESTATETYPE>(state), value);
    }
    uint32_t GetTextureStageState(uint32_t stage, uint32_t state, uint32_t *value) override
    {
        return device_.GetTextureStageState(stage, static_cast<D3DTEXTURESTAGESTATETYPE>(state), value);
    }
    HRESULT SetPixelShader(IDirect3DPixelShader9 *shader) override { return device_.SetPixelShader(shader); }
  private:
    IDirect3DDevice9 &device_;
};

class SpriteTechniques : public CTechnique
{
  public:
    explicit SpriteTechniques(VDX9RENDER &renderer) : CTechnique(&renderer)
    {
        pPassStorage = storage_.data();
    }
  private:
    std::array<uint32_t, 16384> storage_{};
};
} // namespace

TEST_CASE("Sprite techniques render atlas cells with depth, blending and restored state", "[.sprite-fx-gpu]")
{
    REQUIRE(SDL_Init(SDL_INIT_VIDEO) == 0);
    struct QuitSDL { ~QuitSDL() { SDL_Quit(); } } quit;
    REQUIRE(SDL_setenv("DXVK_WSI_DRIVER", "SDL2", 1) == 0);
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Storm sprite effects check", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                         128, 128, SDL_WINDOW_VULKAN | SDL_WINDOW_SHOWN), SDL_DestroyWindow);
    REQUIRE(window);
    const std::unique_ptr<IDirect3D9, ReleaseCom<IDirect3D9>> d3d(Direct3DCreate9(D3D_SDK_VERSION));
    REQUIRE(d3d);
    D3DPRESENT_PARAMETERS parameters{};
    parameters.BackBufferWidth = 128;
    parameters.BackBufferHeight = 128;
    parameters.BackBufferFormat = D3DFMT_X8R8G8B8;
    parameters.BackBufferCount = 1;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    parameters.hDeviceWindow = reinterpret_cast<HWND>(window.get());
    parameters.Windowed = TRUE;
    parameters.EnableAutoDepthStencil = TRUE;
    parameters.AutoDepthStencilFormat = D3DFMT_D16;
    IDirect3DDevice9 *raw = nullptr;
    REQUIRE(SUCCEEDED(d3d->CreateDevice(0, D3DDEVTYPE_HAL, parameters.hDeviceWindow,
                                       D3DCREATE_HARDWARE_VERTEXPROCESSING, &parameters, &raw)));
    const std::unique_ptr<IDirect3DDevice9, ReleaseCom<IDirect3DDevice9>> device(raw);
    SpriteRenderer renderer(*device);
    SpriteTechniques techniques(renderer);
    REQUIRE(techniques.DecodeFile(STORM_SPRITE_FX_TECHNIQUE_FILE));
    IDirect3DTexture9 *rawTexture = nullptr;
    REQUIRE(SUCCEEDED(device->CreateTexture(2, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED,
                                            &rawTexture, nullptr)));
    const std::unique_ptr<IDirect3DTexture9, ReleaseCom<IDirect3DTexture9>> texture(rawTexture);
    D3DLOCKED_RECT lock{};
    REQUIRE(SUCCEEDED(texture->LockRect(0, &lock, nullptr, 0)));
    auto *pixels = static_cast<uint32_t *>(lock.pBits);
    pixels[0] = 0x80ff0000;
    pixels[1] = 0x8000ff00;
    REQUIRE(SUCCEEDED(texture->UnlockRect(0)));
    REQUIRE(SUCCEEDED(device->SetTexture(0, texture.get())));
    REQUIRE(SUCCEEDED(device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT)));
    REQUIRE(SUCCEEDED(device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT)));
    REQUIRE(SUCCEEDED(device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1)));
    REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL)));

    storm::sprite_fx::Definition definition;
    definition.atlasX = 2;
    definition.frames = 2;
    const storm::sprite_fx::Instance instance{&definition, CVECTOR(0.f, 0.f, .5f), 1, 0, 0};
    const CMatrix identity;
    for (const auto *name : {"sprite_fx_add", "sprite_fx_alpha", "sprite_fx_glow",
                             "sprite_fx_add_top", "sprite_fx_alpha_top", "sprite_fx_glow_top"})
    {
        const std::string technique(name);
        const bool onTop = technique.find("_top") != std::string::npos;
        const bool alpha = technique.find("_alpha") != std::string::npos;
        const bool glow = technique.find("_glow") != std::string::npos;
        for (const bool occluded : {false, true})
        {
            for (int cell = 0; cell < 2; ++cell)
            {
                INFO(technique << ", occluded=" << occluded << ", cell=" << cell);
                REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_ZENABLE, TRUE)));
                REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE)));
                REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE)));
                REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_LIGHTING, TRUE)));
                REQUIRE(SUCCEEDED(device->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                                                 D3DCOLOR_XRGB(0, 0, 255), occluded ? 0.f : 1.f, 0)));
                const storm::sprite_fx::Frame frame{true, false, 0, cell, 1};
                const auto vertices = storm::sprite_fx::quad(instance, frame, identity);
                REQUIRE(SUCCEEDED(device->BeginScene()));
                techniques.SetCurrentBlock(name, 0, nullptr);
                REQUIRE(techniques.ExecutePassStart());
                int passes = 0;
                do
                {
                    ++passes;
                    DWORD zWrite = TRUE;
                    REQUIRE(SUCCEEDED(device->GetRenderState(D3DRS_ZWRITEENABLE, &zWrite)));
                    CHECK(zWrite == FALSE);
                    REQUIRE(SUCCEEDED(device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices.data(),
                                                              sizeof(vertices[0]))));
                } while (techniques.ExecutePassNext());
                CHECK(passes == (glow ? 2 : 1));
                REQUIRE(SUCCEEDED(device->EndScene()));
                for (const auto state : {D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_LIGHTING})
                {
                    DWORD value = FALSE;
                    REQUIRE(SUCCEEDED(device->GetRenderState(state, &value)));
                    CHECK(value == TRUE);
                }
                DWORD blend = TRUE;
                REQUIRE(SUCCEEDED(device->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend)));
                CHECK(blend == FALSE);
                IDirect3DSurface9 *rawBack = nullptr, *rawReadback = nullptr;
                REQUIRE(SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &rawBack)));
                const std::unique_ptr<IDirect3DSurface9, ReleaseCom<IDirect3DSurface9>> back(rawBack);
                REQUIRE(SUCCEEDED(device->CreateOffscreenPlainSurface(128, 128, D3DFMT_X8R8G8B8,
                                                                       D3DPOOL_SYSTEMMEM, &rawReadback, nullptr)));
                const std::unique_ptr<IDirect3DSurface9, ReleaseCom<IDirect3DSurface9>> readback(rawReadback);
                REQUIRE(SUCCEEDED(device->GetRenderTargetData(back.get(), readback.get())));
                REQUIRE(SUCCEEDED(readback->LockRect(&lock, nullptr, D3DLOCK_READONLY)));
                const auto row = reinterpret_cast<const uint32_t *>(
                    static_cast<const uint8_t *>(lock.pBits) + 64 * lock.Pitch);
                const uint32_t pixel = row[64];
                REQUIRE(SUCCEEDED(readback->UnlockRect()));
                const bool hidden = occluded && !onTop;
                const int amount = hidden ? 0 : alpha ? 128 : 255;
                CHECK(static_cast<int>((pixel >> 16) & 255) == Approx(cell == 0 ? amount : 0).margin(2));
                CHECK(static_cast<int>((pixel >> 8) & 255) == Approx(cell == 1 ? amount : 0).margin(2));
                CHECK(static_cast<int>(pixel & 255) == Approx(!hidden && (alpha || glow) ? 127 : 255).margin(2));
                REQUIRE(SUCCEEDED(device->Present(nullptr, nullptr, nullptr, nullptr)));
            }
        }
    }
}

#endif
