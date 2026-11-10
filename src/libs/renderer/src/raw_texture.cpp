#include "raw_texture.h"

#include <stb_image.h>

#include <d3d9.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace storm::raw_texture
{
namespace
{
constexpr uint32_t kDdsHeaderSize = 128;
constexpr uint32_t DDSD_MIPMAPCOUNT = 0x20000;
constexpr uint32_t DDPF_ALPHAPIXELS = 0x1;
constexpr uint32_t DDPF_FOURCC = 0x4;
constexpr uint32_t DDPF_RGB = 0x40;
constexpr uint32_t DDSCAPS2_CUBEMAP = 0x200;
constexpr uint32_t DDSCAPS2_VOLUME = 0x200000;

uint32_t readU32(std::span<const uint8_t> bytes, size_t offset)
{
    uint32_t value;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}

constexpr uint32_t fourCC(char a, char b, char c, char d)
{
    return static_cast<uint32_t>(static_cast<uint8_t>(a)) | (static_cast<uint32_t>(static_cast<uint8_t>(b)) << 8) |
           (static_cast<uint32_t>(static_cast<uint8_t>(c)) << 16) |
           (static_cast<uint32_t>(static_cast<uint8_t>(d)) << 24);
}

bool isCompressed(Format format)
{
    return format == Format::DXT1 || format == Format::DXT3 || format == Format::DXT5;
}

uint32_t bytesPerUnit(Format format)
{
    switch (format)
    {
    case Format::DXT1:
        return 8;
    case Format::DXT3:
    case Format::DXT5:
        return 16;
    case Format::A8R8G8B8:
    case Format::X8R8G8B8:
        return 4;
    default:
        return 2;
    }
}

struct Masks
{
    uint32_t r, g, b, a;
    bool operator==(const Masks &) const = default;
};

struct Source
{
    Format format;
    uint32_t sourceBytesPerPixel; // 3 for 24-bit sources that need expansion, 0 for same-layout copy
    bool swapRB;
};

Source detectFormat(std::span<const uint8_t> bytes)
{
    const auto pfFlags = readU32(bytes, 80);
    if (pfFlags & DDPF_FOURCC)
    {
        switch (readU32(bytes, 84))
        {
        case fourCC('D', 'X', 'T', '1'):
            return {Format::DXT1, 0, false};
        case fourCC('D', 'X', 'T', '2'):
        case fourCC('D', 'X', 'T', '3'):
            return {Format::DXT3, 0, false};
        case fourCC('D', 'X', 'T', '4'):
        case fourCC('D', 'X', 'T', '5'):
            return {Format::DXT5, 0, false};
        default:
            throw std::runtime_error("unsupported DDS FourCC format");
        }
    }
    if (!(pfFlags & DDPF_RGB))
        throw std::runtime_error("unsupported DDS pixel format");

    const auto bitCount = readU32(bytes, 88);
    Masks masks{readU32(bytes, 92), readU32(bytes, 96), readU32(bytes, 100),
                (pfFlags & DDPF_ALPHAPIXELS) ? readU32(bytes, 104) : 0u};
    if (bitCount == 32)
    {
        if (masks == Masks{0xff0000, 0xff00, 0xff, 0xff000000})
            return {Format::A8R8G8B8, 0, false};
        if (masks == Masks{0xff0000, 0xff00, 0xff, 0})
            return {Format::X8R8G8B8, 0, false};
        if (masks == Masks{0xff, 0xff00, 0xff0000, 0xff000000})
            return {Format::A8R8G8B8, 0, true};
        if (masks == Masks{0xff, 0xff00, 0xff0000, 0})
            return {Format::X8R8G8B8, 0, true};
    }
    else if (bitCount == 24)
    {
        if (masks.r == 0xff0000 && masks.g == 0xff00 && masks.b == 0xff)
            return {Format::X8R8G8B8, 3, false};
        if (masks.r == 0xff && masks.g == 0xff00 && masks.b == 0xff0000)
            return {Format::X8R8G8B8, 3, true};
    }
    else if (bitCount == 16)
    {
        if (masks == Masks{0xf800, 0x7e0, 0x1f, 0})
            return {Format::R5G6B5, 0, false};
        if (masks == Masks{0x7c00, 0x3e0, 0x1f, 0x8000})
            return {Format::A1R5G5B5, 0, false};
        if (masks == Masks{0x7c00, 0x3e0, 0x1f, 0})
            return {Format::X1R5G5B5, 0, false};
        if (masks == Masks{0xf00, 0xf0, 0xf, 0xf000})
            return {Format::A4R4G4B4, 0, false};
    }
    throw std::runtime_error("unsupported DDS RGB layout");
}
} // namespace

uint32_t formatToD3D(Format format)
{
    switch (format)
    {
    case Format::DXT1:
        return D3DFMT_DXT1;
    case Format::DXT3:
        return D3DFMT_DXT3;
    case Format::DXT5:
        return D3DFMT_DXT5;
    case Format::A8R8G8B8:
        return D3DFMT_A8R8G8B8;
    case Format::X8R8G8B8:
        return D3DFMT_X8R8G8B8;
    case Format::R5G6B5:
        return D3DFMT_R5G6B5;
    case Format::A1R5G5B5:
        return D3DFMT_A1R5G5B5;
    case Format::X1R5G5B5:
        return D3DFMT_X1R5G5B5;
    case Format::A4R4G4B4:
        return D3DFMT_A4R4G4B4;
    }
    return D3DFMT_UNKNOWN;
}

Image parseDds(std::span<const uint8_t> bytes)
{
    if (bytes.size() < kDdsHeaderSize || readU32(bytes, 0) != fourCC('D', 'D', 'S', ' ') || readU32(bytes, 4) != 124)
        throw std::runtime_error("invalid DDS header");
    if (readU32(bytes, 112) & (DDSCAPS2_CUBEMAP | DDSCAPS2_VOLUME))
        throw std::runtime_error("DDS cube and volume textures are not supported");

    const auto source = detectFormat(bytes);
    const auto flags = readU32(bytes, 8);
    uint32_t height = readU32(bytes, 12);
    uint32_t width = readU32(bytes, 16);
    if (width == 0 || height == 0 || width > 16384 || height > 16384)
        throw std::runtime_error("invalid DDS dimensions");
    uint32_t mipCount = (flags & DDSD_MIPMAPCOUNT) ? std::max(readU32(bytes, 28), 1u) : 1u;

    Image image{source.format, {}};
    const auto unit = bytesPerUnit(source.format);
    size_t offset = kDdsHeaderSize;
    for (uint32_t level = 0; level < mipCount; ++level)
    {
        Level out{width, height, 0, 0, {}};
        size_t sourceSize;
        if (isCompressed(source.format))
        {
            out.pitch = std::max(1u, (width + 3) / 4) * unit;
            out.rows = std::max(1u, (height + 3) / 4);
            sourceSize = static_cast<size_t>(out.pitch) * out.rows;
        }
        else
        {
            out.pitch = width * unit;
            out.rows = height;
            const auto sourceBpp = source.sourceBytesPerPixel ? source.sourceBytesPerPixel : unit;
            sourceSize = static_cast<size_t>(width) * sourceBpp * height;
        }
        if (offset + sourceSize > bytes.size())
        {
            if (level == 0)
                throw std::runtime_error("truncated DDS data");
            break; // keep the mip levels that are present
        }

        const auto *src = bytes.data() + offset;
        if (source.sourceBytesPerPixel == 3)
        {
            out.data.resize(static_cast<size_t>(width) * height * 4);
            for (size_t i = 0, n = static_cast<size_t>(width) * height; i < n; ++i)
            {
                const auto *p = src + i * 3;
                auto *d = out.data.data() + i * 4;
                d[0] = source.swapRB ? p[2] : p[0];
                d[1] = p[1];
                d[2] = source.swapRB ? p[0] : p[2];
                d[3] = 0xff;
            }
        }
        else
        {
            out.data.assign(src, src + sourceSize);
            if (source.swapRB)
                for (size_t i = 0; i + 3 < out.data.size(); i += 4)
                    std::swap(out.data[i], out.data[i + 2]);
        }

        image.levels.push_back(std::move(out));
        offset += sourceSize;
        if (width == 1 && height == 1)
            break;
        width = std::max(1u, width / 2);
        height = std::max(1u, height / 2);
    }
    return image;
}

Image decodeImage(std::span<const uint8_t> bytes)
{
    int width = 0, height = 0, channels = 0;
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, 4),
        stbi_image_free);
    if (!pixels)
        throw std::runtime_error(std::string("unable to decode image: ") + stbi_failure_reason());

    Level level{static_cast<uint32_t>(width), static_cast<uint32_t>(height), static_cast<uint32_t>(width) * 4,
                static_cast<uint32_t>(height), {}};
    level.data.resize(static_cast<size_t>(width) * height * 4);
    const auto *src = pixels.get();
    for (size_t i = 0; i < level.data.size(); i += 4)
    {
        level.data[i] = src[i + 2];
        level.data[i + 1] = src[i + 1];
        level.data[i + 2] = src[i];
        level.data[i + 3] = src[i + 3];
    }
    Image image{Format::A8R8G8B8, {}};
    image.levels.push_back(std::move(level));
    return image;
}

Image load(const std::filesystem::path &path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        throw std::runtime_error("unable to open file");
    const auto size = file.tellg();
    if (size <= 0 || size > std::numeric_limits<int>::max())
        throw std::runtime_error("invalid file size");
    file.seekg(0);
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    if (!file.read(reinterpret_cast<char *>(bytes.data()), size))
        throw std::runtime_error("unable to read file");

    if (bytes.size() >= 4 && std::memcmp(bytes.data(), "DDS ", 4) == 0)
        return parseDds(bytes);
    return decodeImage(bytes);
}

IDirect3DTexture9 *createTexture(IDirect3DDevice9 *device, const Image &image)
{
    if (!device || image.levels.empty())
        throw std::invalid_argument("invalid raw texture or device");

    IDirect3DTexture9 *texture = nullptr;
    const auto &top = image.levels.front();
    if (FAILED(device->CreateTexture(top.width, top.height, static_cast<UINT>(image.levels.size()), 0,
                                     static_cast<D3DFORMAT>(formatToD3D(image.format)), D3DPOOL_MANAGED, &texture,
                                     nullptr)) ||
        !texture)
        throw std::runtime_error("CreateTexture failed");

    for (UINT i = 0; i < image.levels.size(); ++i)
    {
        const auto &level = image.levels[i];
        D3DLOCKED_RECT locked{};
        if (FAILED(texture->LockRect(i, &locked, nullptr, 0)) || !locked.pBits)
        {
            texture->Release();
            throw std::runtime_error("LockRect failed");
        }
        const auto rowBytes = std::min<uint32_t>(level.pitch, static_cast<uint32_t>(locked.Pitch));
        for (uint32_t row = 0; row < level.rows; ++row)
            std::memcpy(static_cast<uint8_t *>(locked.pBits) + static_cast<size_t>(row) * locked.Pitch,
                        level.data.data() + static_cast<size_t>(row) * level.pitch, rowBytes);
        texture->UnlockRect(i);
    }
    return texture;
}
} // namespace storm::raw_texture
