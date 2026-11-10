#include <SDL2/SDL.h>
#include <d3d9.h>
#include "screenshot.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#include <stb_image.h>

#include <cstdio>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <fstream>
#include <iterator>
#include <stdexcept>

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

void verifyScreenshot(IDirect3DDevice9 *device, D3DCOLOR foreground, D3DCOLOR background)
{
    const auto image = storm::screenshot::captureBackBuffer(device);
    if (image.width != 640 || image.height != 480)
        throw std::runtime_error("Screenshot backbuffer size is incorrect");
    const auto center = (240 * image.width + 320) * 3;
    if (image.rgb[center] != ((foreground >> 16) & 255) ||
        image.rgb[center + 1] != ((foreground >> 8) & 255) || image.rgb[center + 2] != (foreground & 255))
        throw std::runtime_error("Screenshot RGB channels do not match the rendered triangle");
    for (const auto sample : {std::pair{80, foreground}, std::pair{440, background}})
    {
        const auto offset = (sample.first * image.width + 320) * 3;
        if (image.rgb[offset] != ((sample.second >> 16) & 255) ||
            image.rgb[offset + 1] != ((sample.second >> 8) & 255) ||
            image.rgb[offset + 2] != (sample.second & 255))
            throw std::runtime_error("Screenshot vertical orientation is incorrect");
    }

    IDirect3DSurface9 *rawOriginal = nullptr, *rawAlternate = nullptr;
    if (!check(device->GetRenderTarget(0, &rawOriginal), "Get original render target"))
        throw std::runtime_error("Unable to get original render target");
    const std::unique_ptr<IDirect3DSurface9, ComRelease<IDirect3DSurface9>> original(rawOriginal);
    if (!check(device->CreateRenderTarget(16, 16, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0,
                                          FALSE, &rawAlternate, nullptr), "Create alternate render target"))
        throw std::runtime_error("Unable to create alternate render target");
    const std::unique_ptr<IDirect3DSurface9, ComRelease<IDirect3DSurface9>> alternate(rawAlternate);
    if (!check(device->SetRenderTarget(0, alternate.get()), "Set alternate render target"))
        throw std::runtime_error("Unable to set alternate render target");
    const auto backBufferImage = storm::screenshot::captureBackBuffer(device);
    if (!check(device->SetRenderTarget(0, original.get()), "Restore render target") ||
        backBufferImage.rgb != image.rgb || backBufferImage.width != image.width || backBufferImage.height != image.height)
        throw std::runtime_error("Screenshot captured the current render target instead of the backbuffer");

    const auto directory = std::filesystem::temp_directory_path() /
        ("storm-gpu-screenshot-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct RemoveDirectory
    {
        std::filesystem::path path;
        ~RemoveDirectory() { std::filesystem::remove_all(path); }
    } cleanup{directory};
    const auto request = storm::screenshot::makeRequest((directory / "profile" / "Rank1.jpg").string(), 160, 120);
    storm::screenshot::save(image, request);
    std::ifstream file(request.path, std::ios::binary);
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    int width = 0, height = 0, channels = 0;
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, 3),
        stbi_image_free);
    if (!pixels || width != 160 || height != 120)
        throw std::runtime_error("Screenshot JPEG cannot be decoded at the requested size");
    const auto index = (60 * width + 80) * 3;
    for (int channel = 0; channel < 3; ++channel)
    {
        if (std::abs(static_cast<int>(pixels.get()[index + channel]) - image.rgb[center + channel]) > 5)
            throw std::runtime_error("Screenshot JPEG colors do not match the rendered triangle");
    }
    const auto decoded = storm::screenshot::loadJpeg(request.path);
    const std::unique_ptr<IDirect3DTexture9, ComRelease<IDirect3DTexture9>> texture(
        storm::screenshot::createTexture(device, decoded));
    D3DLOCKED_RECT locked{};
    if (!check(texture->LockRect(0, &locked, nullptr, D3DLOCK_READONLY), "Lock uploaded rank texture"))
        throw std::runtime_error("Unable to read uploaded rank texture");
    const auto *pixel = static_cast<const uint8_t *>(locked.pBits) + 60 * locked.Pitch + 80 * 4;
    const bool matches = pixel[0] == decoded.rgb[index + 2] && pixel[1] == decoded.rgb[index + 1] &&
                         pixel[2] == decoded.rgb[index] && pixel[3] == 255;
    if (!check(texture->UnlockRect(0), "Unlock uploaded rank texture") || !matches)
        throw std::runtime_error("Uploaded rank screenshot texture has incorrect colors");
}
}

int main() try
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
        if (frame == 0)
            verifyScreenshot(device.get(), triangleColor, color);
        if (!check(device->Present(nullptr, nullptr, nullptr, nullptr), "Present"))
            return EXIT_FAILURE;
    }
    DWORD qualityLevels = 0;
    if (SUCCEEDED(d3d->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, parameters.BackBufferFormat,
                                                 TRUE, D3DMULTISAMPLE_2_SAMPLES, &qualityLevels)))
    {
        parameters.MultiSampleType = D3DMULTISAMPLE_2_SAMPLES;
        if (!check(device->Reset(&parameters), "Reset for multisampled screenshot") ||
            !check(device->Clear(0, nullptr, D3DCLEAR_TARGET, triangleColor, 1.0f, 0), "Clear multisampled backbuffer") ||
            !check(device->BeginScene(), "Begin multisampled scene") ||
            !check(device->EndScene(), "End multisampled scene"))
            return EXIT_FAILURE;
        verifyScreenshot(device.get(), triangleColor, triangleColor);
        std::printf("PASS: multisampled backbuffer resolve and JPEG texture upload.\n");
    }
    else
        std::printf("2x MSAA is unsupported by this adapter; multisampled screenshot check not run.\n");

    if (SUCCEEDED(d3d->CheckDeviceType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DFMT_R5G6B5, TRUE)))
    {
        parameters.BackBufferFormat = D3DFMT_R5G6B5;
        parameters.MultiSampleType = D3DMULTISAMPLE_NONE;
        constexpr auto red = D3DCOLOR_XRGB(255, 0, 0);
        if (!check(device->Reset(&parameters), "Reset for RGB565 screenshot") ||
            !check(device->Clear(0, nullptr, D3DCLEAR_TARGET, red, 1.0f, 0), "Clear RGB565 backbuffer") ||
            !check(device->BeginScene(), "Begin RGB565 scene") ||
            !check(device->EndScene(), "End RGB565 scene"))
            return EXIT_FAILURE;
        verifyScreenshot(device.get(), red, red);
        std::printf("PASS: RGB565 backbuffer capture and JPEG texture upload.\n");
    }
    else
        std::printf("RGB565 windowed backbuffers are unsupported by this adapter; format check not run.\n");

    std::printf("PASS: verified rendered pixels, resized JPEG capture/texture upload, and %d native D3D9 frames.\n", frameCount);
    return EXIT_SUCCESS;
}
catch (const std::exception &error)
{
    std::fprintf(stderr, "D3D9 graphics check failed: %s\n", error.what());
    return EXIT_FAILURE;
}
