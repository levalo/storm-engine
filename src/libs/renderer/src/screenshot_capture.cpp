#include "screenshot.h"

#include <d3d9.h>

#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace storm::screenshot
{
namespace
{
struct ComRelease
{
    template <typename T> void operator()(T *surface) const
    {
        if (surface)
            surface->Release();
    }
};
using Surface = std::unique_ptr<IDirect3DSurface9, ComRelease>;

void check(HRESULT result, const char *operation)
{
    if (FAILED(result))
        throw std::runtime_error(std::string(operation) + " failed (HRESULT " +
                                 std::to_string(static_cast<int32_t>(result)) + ")");
}

struct SurfaceUnlock
{
    IDirect3DSurface9 *surface;
    ~SurfaceUnlock()
    {
        if (surface)
            surface->UnlockRect();
    }
};
}

Image captureBackBuffer(IDirect3DDevice9 *device)
{
    if (!device)
        throw std::invalid_argument("Screenshot requires an initialized D3D9 device");
    IDirect3DSurface9 *raw = nullptr;
    check(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &raw), "GetBackBuffer");
    const Surface backBuffer(raw);
    D3DSURFACE_DESC description{};
    check(backBuffer->GetDesc(&description), "GetDesc");
    if (!description.Width || !description.Height ||
        static_cast<uint64_t>(description.Width) * description.Height > std::numeric_limits<int>::max() / 3)
        throw std::runtime_error("Backbuffer dimensions exceed the image codec's RGB buffer range");
    const bool bgra = description.Format == D3DFMT_X8R8G8B8 || description.Format == D3DFMT_A8R8G8B8;
    const bool rgba = description.Format == D3DFMT_X8B8G8R8 || description.Format == D3DFMT_A8B8G8R8;
    const bool rgb565 = description.Format == D3DFMT_R5G6B5;
    if (!bgra && !rgba && !rgb565)
        throw std::runtime_error("Unsupported screenshot backbuffer format " +
                                 std::to_string(static_cast<int>(description.Format)));

    Surface resolved;
    auto *source = backBuffer.get();
    if (description.MultiSampleType != D3DMULTISAMPLE_NONE)
    {
        raw = nullptr;
        check(device->CreateRenderTarget(description.Width, description.Height, description.Format,
                                         D3DMULTISAMPLE_NONE, 0, FALSE, &raw, nullptr), "CreateRenderTarget");
        resolved.reset(raw);
        check(device->StretchRect(source, nullptr, resolved.get(), nullptr, D3DTEXF_NONE), "Resolve backbuffer");
        source = resolved.get();
    }
    raw = nullptr;
    check(device->CreateOffscreenPlainSurface(description.Width, description.Height, description.Format,
                                              D3DPOOL_SYSTEMMEM, &raw, nullptr), "CreateOffscreenPlainSurface");
    const Surface readback(raw);
    check(device->GetRenderTargetData(source, readback.get()), "GetRenderTargetData");

    Image image{static_cast<int>(description.Width), static_cast<int>(description.Height), {}};
    image.rgb.resize(static_cast<size_t>(image.width) * image.height * 3);
    D3DLOCKED_RECT locked{};
    check(readback->LockRect(&locked, nullptr, D3DLOCK_READONLY), "LockRect");
    SurfaceUnlock unlock{readback.get()};
    const int pixelBytes = rgb565 ? 2 : 4;
    if (!locked.pBits || locked.Pitch < image.width * pixelBytes)
        throw std::runtime_error("Invalid screenshot readback row pitch");
    for (int y = 0; y < image.height; ++y)
    {
        const auto *row = static_cast<const uint8_t *>(locked.pBits) + static_cast<size_t>(y) * locked.Pitch;
        auto *output = image.rgb.data() + static_cast<size_t>(y) * image.width * 3;
        for (int x = 0; x < image.width; ++x)
        {
            const auto *pixel = row + x * pixelBytes;
            if (rgb565)
            {
                uint16_t value;
                std::memcpy(&value, pixel, sizeof(value));
                output[x * 3] = static_cast<uint8_t>(((value >> 11) & 31) * 255 / 31);
                output[x * 3 + 1] = static_cast<uint8_t>(((value >> 5) & 63) * 255 / 63);
                output[x * 3 + 2] = static_cast<uint8_t>((value & 31) * 255 / 31);
            }
            else
            {
                output[x * 3] = pixel[bgra ? 2 : 0];
                output[x * 3 + 1] = pixel[1];
                output[x * 3 + 2] = pixel[bgra ? 0 : 2];
            }
        }
    }
    const auto result = readback->UnlockRect();
    unlock.surface = nullptr;
    check(result, "UnlockRect");
    return image;
}

IDirect3DTexture9 *createTexture(IDirect3DDevice9 *device, const Image &image)
{
    if (!device || image.width <= 0 || image.height <= 0 ||
        static_cast<uint64_t>(image.width) * image.height > std::numeric_limits<int>::max() / 4 ||
        image.rgb.size() != static_cast<size_t>(image.width) * image.height * 3)
        throw std::invalid_argument("Invalid rank screenshot texture image or device");
    IDirect3DTexture9 *raw = nullptr;
    check(device->CreateTexture(image.width, image.height, 1, 0, D3DFMT_A8R8G8B8,
                                D3DPOOL_MANAGED, &raw, nullptr), "Create rank screenshot texture");
    std::unique_ptr<IDirect3DTexture9, ComRelease> texture(raw);
    IDirect3DSurface9 *rawSurface = nullptr;
    check(texture->GetSurfaceLevel(0, &rawSurface), "Get rank screenshot surface");
    const Surface surface(rawSurface);
    D3DLOCKED_RECT locked{};
    check(surface->LockRect(&locked, nullptr, 0), "Lock rank screenshot texture");
    SurfaceUnlock unlock{surface.get()};
    if (!locked.pBits || locked.Pitch < image.width * 4)
        throw std::runtime_error("Invalid rank screenshot texture row pitch");
    for (int y = 0; y < image.height; ++y)
    {
        const auto *input = image.rgb.data() + static_cast<size_t>(y) * image.width * 3;
        auto *output = static_cast<uint8_t *>(locked.pBits) + static_cast<size_t>(y) * locked.Pitch;
        for (int x = 0; x < image.width; ++x)
        {
            output[x * 4] = input[x * 3 + 2];
            output[x * 4 + 1] = input[x * 3 + 1];
            output[x * 4 + 2] = input[x * 3];
            output[x * 4 + 3] = 255;
        }
    }
    const auto result = surface->UnlockRect();
    unlock.surface = nullptr;
    check(result, "Unlock rank screenshot texture");
    return texture.release();
}
}
