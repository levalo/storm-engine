#include <SDL2/SDL.h>
#include <d3d9.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace
{
struct SDLQuitGuard
{
    ~SDLQuitGuard()
    {
        SDL_Quit();
    }
};

template <typename T> struct ComRelease
{
    void operator()(T *object) const
    {
        if (object)
            object->Release();
    }
};

bool check(HRESULT result, const char *operation)
{
    if (SUCCEEDED(result))
        return true;
    std::fprintf(stderr, "%s failed: HRESULT 0x%08x\n", operation, static_cast<unsigned>(result));
    return false;
}

bool verifyPixels(IDirect3DDevice9 *device, D3DCOLOR background, D3DCOLOR foreground)
{
    IDirect3DSurface9 *rawTarget = nullptr;
    if (!check(device->GetRenderTarget(0, &rawTarget), "GetRenderTarget"))
        return false;
    const std::unique_ptr<IDirect3DSurface9, ComRelease<IDirect3DSurface9>> target(rawTarget);

    IDirect3DSurface9 *rawReadback = nullptr;
    if (!check(device->CreateOffscreenPlainSurface(640, 480, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM,
                                                 &rawReadback, nullptr), "CreateOffscreenPlainSurface"))
        return false;
    const std::unique_ptr<IDirect3DSurface9, ComRelease<IDirect3DSurface9>> readback(rawReadback);
    if (!check(device->GetRenderTargetData(target.get(), readback.get()), "GetRenderTargetData"))
        return false;

    D3DLOCKED_RECT locked{};
    if (!check(readback->LockRect(&locked, nullptr, D3DLOCK_READONLY), "LockRect"))
        return false;
    const auto *pixels = static_cast<const unsigned char *>(locked.pBits);
    D3DCOLOR corner = 0, center = 0;
    std::memcpy(&corner, pixels + 10 * locked.Pitch + 10 * sizeof(D3DCOLOR), sizeof(corner));
    std::memcpy(&center, pixels + 240 * locked.Pitch + 320 * sizeof(D3DCOLOR), sizeof(center));
    if (!check(readback->UnlockRect(), "UnlockRect"))
        return false;

    constexpr D3DCOLOR rgbMask = 0x00ffffff;
    if ((corner & rgbMask) != (background & rgbMask) || (center & rgbMask) != (foreground & rgbMask))
    {
        std::fprintf(stderr, "Pixel verification failed: background 0x%08x (expected 0x%08x), "
                             "triangle 0x%08x (expected 0x%08x).\n",
                     static_cast<unsigned>(corner & rgbMask), static_cast<unsigned>(background & rgbMask),
                     static_cast<unsigned>(center & rgbMask), static_cast<unsigned>(foreground & rgbMask));
        return false;
    }
    return true;
}
}

int main()
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    const SDLQuitGuard sdlGuard;
    if (SDL_setenv("DXVK_WSI_DRIVER", "SDL2", 1) != 0)
    {
        std::fprintf(stderr, "Unable to select DXVK's SDL2 window-system driver: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    const std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Storm ARM64 D3D9 check", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                         640, 480, SDL_WINDOW_VULKAN | SDL_WINDOW_SHOWN),
        SDL_DestroyWindow);
    if (!window)
    {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }

    const std::unique_ptr<IDirect3D9, ComRelease<IDirect3D9>> d3d(Direct3DCreate9(D3D_SDK_VERSION));
    if (!d3d)
    {
        std::fprintf(stderr, "Direct3DCreate9 failed. Check the DXVK log and Vulkan/MoltenVK installation.\n");
        return EXIT_FAILURE;
    }
    D3DADAPTER_IDENTIFIER9 adapter{};
    if (!check(d3d->GetAdapterIdentifier(D3DADAPTER_DEFAULT, 0, &adapter), "GetAdapterIdentifier"))
        return EXIT_FAILURE;
    std::printf("D3D9 adapter: %s\n", adapter.Description);

    D3DPRESENT_PARAMETERS parameters{};
    parameters.BackBufferWidth = 640;
    parameters.BackBufferHeight = 480;
    parameters.BackBufferFormat = D3DFMT_X8R8G8B8;
    parameters.BackBufferCount = 1;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    parameters.hDeviceWindow = reinterpret_cast<HWND>(window.get());
    parameters.Windowed = TRUE;
    parameters.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
    IDirect3DDevice9 *rawDevice = nullptr;
    if (!check(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, parameters.hDeviceWindow,
                               D3DCREATE_HARDWARE_VERTEXPROCESSING, &parameters, &rawDevice), "CreateDevice"))
        return EXIT_FAILURE;
    const std::unique_ptr<IDirect3DDevice9, ComRelease<IDirect3DDevice9>> device(rawDevice);

    struct Vertex
    {
        float x, y, z, rhw;
        D3DCOLOR color;
    };
    const auto triangleColor = D3DCOLOR_XRGB(240, 180, 40);
    const Vertex vertices[]{
        {320.0f, 60.0f, 0.5f, 1.0f, triangleColor},
        {100.0f, 400.0f, 0.5f, 1.0f, triangleColor},
        {540.0f, 400.0f, 0.5f, 1.0f, triangleColor},
    };
    if (!check(device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE), "SetFVF") ||
        !check(device->SetRenderState(D3DRS_LIGHTING, FALSE), "Disable lighting") ||
        !check(device->SetRenderState(D3DRS_ZENABLE, FALSE), "Disable depth testing") ||
        !check(device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE), "Disable culling") ||
        !check(device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1), "Select color operation") ||
        !check(device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE), "Select diffuse color"))
        return EXIT_FAILURE;

    constexpr int frameCount = 120;
    for (int frame = 0; frame < frameCount; ++frame)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                std::fprintf(stderr, "Graphics check closed before completing %d frames.\n", frameCount);
                return EXIT_FAILURE;
            }
        }
        const auto color = D3DCOLOR_XRGB(20, 40 + frame, 100);
        if (!check(device->Clear(0, nullptr, D3DCLEAR_TARGET, color, 1.0f, 0), "Clear") ||
            !check(device->BeginScene(), "BeginScene") ||
            !check(device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, vertices, sizeof(Vertex)), "DrawPrimitiveUP") ||
            !check(device->EndScene(), "EndScene"))
            return EXIT_FAILURE;
        if (frame == 0 && !verifyPixels(device.get(), color, triangleColor))
            return EXIT_FAILURE;
        if (!check(device->Present(nullptr, nullptr, nullptr, nullptr), "Present"))
            return EXIT_FAILURE;
    }
    std::printf("PASS: verified rendered pixels and presented %d native D3D9 frames.\n", frameCount);
    return EXIT_SUCCESS;
}
