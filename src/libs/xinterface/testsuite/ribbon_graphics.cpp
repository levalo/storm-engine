#ifdef __APPLE__

#include "../src/xi_clip.h"
#include "../../renderer/src/s_device.h"
#include "../../renderer/src/screenshot.h"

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

class ClipRenderer : public DX9RENDER
{
  public:
    explicit ClipRenderer(IDirect3DDevice9 &device) : m_device(device) {}
    void *GetD3DDevice() override { return &m_device; }
    HRESULT GetViewport(D3DVIEWPORT9 *viewport) override { return m_device.GetViewport(viewport); }
    uint32_t SetRenderState(uint32_t state, uint32_t value) override
    {
        return m_device.SetRenderState(static_cast<D3DRENDERSTATETYPE>(state), value);
    }
  private:
    IDirect3DDevice9 &m_device;
};
} // namespace

TEST_CASE("Ribbon clipping scales, intersects and restores GPU state", "[.ribbon-gpu]")
{
    REQUIRE(SDL_Init(SDL_INIT_VIDEO) == 0);
    struct QuitSDL { ~QuitSDL() { SDL_Quit(); } } quit;
    REQUIRE(SDL_setenv("DXVK_WSI_DRIVER", "SDL2", 1) == 0);
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Storm ribbon clipping check", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                         640, 480, SDL_WINDOW_VULKAN | SDL_WINDOW_SHOWN), SDL_DestroyWindow);
    REQUIRE(window);
    const std::unique_ptr<IDirect3D9, ReleaseCom<IDirect3D9>> d3d(Direct3DCreate9(D3D_SDK_VERSION));
    REQUIRE(d3d);
    D3DPRESENT_PARAMETERS parameters{};
    parameters.BackBufferWidth = 640;
    parameters.BackBufferHeight = 480;
    parameters.BackBufferFormat = D3DFMT_X8R8G8B8;
    parameters.BackBufferCount = 1;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    parameters.hDeviceWindow = reinterpret_cast<HWND>(window.get());
    parameters.Windowed = TRUE;
    IDirect3DDevice9 *raw = nullptr;
    REQUIRE(SUCCEEDED(d3d->CreateDevice(0, D3DDEVTYPE_HAL, parameters.hDeviceWindow,
                                       D3DCREATE_HARDWARE_VERTEXPROCESSING, &parameters, &raw)));
    const std::unique_ptr<IDirect3DDevice9, ReleaseCom<IDirect3DDevice9>> device(raw);
    ClipRenderer renderer(*device);
    REQUIRE(SUCCEEDED(device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE)));
    REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_LIGHTING, FALSE)));
    REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_ZENABLE, FALSE)));
    REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE)));
    REQUIRE(SUCCEEDED(device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1)));
    REQUIRE(SUCCEEDED(device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE)));
    REQUIRE(SUCCEEDED(device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE)));
    RECT original{};
    REQUIRE(SUCCEEDED(device->GetScissorRect(&original)));
    REQUIRE(SUCCEEDED(device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 255), 1.f, 0)));
    REQUIRE(SUCCEEDED(device->BeginScene()));
    const auto fill = [&device](D3DCOLOR color)
    {
        struct Vertex { float x, y, z, rhw; D3DCOLOR color; };
        const Vertex quad[] = {{-.5f, -.5f, .5f, 1.f, color}, {-.5f, 479.5f, .5f, 1.f, color},
                               {639.5f, -.5f, .5f, 1.f, color}, {639.5f, 479.5f, .5f, 1.f, color}};
        REQUIRE(SUCCEEDED(device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex))));
    };
    {
        XI_Clip outer(renderer, XYRECT(200, 150, 600, 450), XYPOINT(800, 600));
        fill(D3DCOLOR_XRGB(255, 0, 0));
        {
            XI_Clip inner(renderer, XYRECT(0, 225, 500, 600), XYPOINT(800, 600));
            fill(D3DCOLOR_XRGB(0, 255, 0));
        }
        RECT restored{};
        REQUIRE(SUCCEEDED(device->GetScissorRect(&restored)));
        CHECK(restored.left == 160);
        CHECK(restored.top == 120);
        CHECK(restored.right == 480);
        CHECK(restored.bottom == 360);
    }
    REQUIRE(SUCCEEDED(device->EndScene()));
    DWORD enabled = TRUE;
    REQUIRE(SUCCEEDED(device->GetRenderState(D3DRS_SCISSORTESTENABLE, &enabled)));
    CHECK(enabled == FALSE);
    RECT restored{};
    REQUIRE(SUCCEEDED(device->GetScissorRect(&restored)));
    CHECK(restored.left == original.left);
    CHECK(restored.top == original.top);
    CHECK(restored.right == original.right);
    CHECK(restored.bottom == original.bottom);
    const auto image = storm::screenshot::captureBackBuffer(device.get());
    const auto pixel = [&image](int x, int y)
    {
        const size_t offset = (y * image.width + x) * 3;
        return D3DCOLOR_XRGB(image.rgb[offset], image.rgb[offset + 1], image.rgb[offset + 2]);
    };
    CHECK(pixel(10, 10) == D3DCOLOR_XRGB(0, 0, 255));
    CHECK(pixel(200, 150) == D3DCOLOR_XRGB(255, 0, 0));
    CHECK(pixel(200, 240) == D3DCOLOR_XRGB(0, 255, 0));
    CHECK(pixel(450, 240) == D3DCOLOR_XRGB(255, 0, 0));
    CHECK(pixel(200, 400) == D3DCOLOR_XRGB(0, 0, 255));
    REQUIRE(SUCCEEDED(device->Present(nullptr, nullptr, nullptr, nullptr)));
}

#endif
