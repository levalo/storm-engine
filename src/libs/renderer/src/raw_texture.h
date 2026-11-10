#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

struct IDirect3DDevice9;
struct IDirect3DTexture9;

// Loading of raw (non-.tx) textures on platforms without D3DX.
namespace storm::raw_texture
{
enum class Format
{
    DXT1,
    DXT3,
    DXT5,
    A8R8G8B8,
    X8R8G8B8,
    R5G6B5,
    A1R5G5B5,
    X1R5G5B5,
    A4R4G4B4,
};

struct Level
{
    uint32_t width;
    uint32_t height;
    // rows of pixels (or 4x4 blocks for DXT), tightly packed
    uint32_t pitch;
    uint32_t rows;
    std::vector<uint8_t> data;
};

struct Image
{
    Format format;
    std::vector<Level> levels;
};

uint32_t formatToD3D(Format format);

// Parses a DDS file. 24-bit RGB is expanded to X8R8G8B8. Throws std::runtime_error on unsupported input.
Image parseDds(std::span<const uint8_t> bytes);

// Decodes JPEG/PNG/TGA/BMP into a single A8R8G8B8 level.
Image decodeImage(std::span<const uint8_t> bytes);

Image load(const std::filesystem::path &path);

IDirect3DTexture9 *createTexture(IDirect3DDevice9 *device, const Image &image);
} // namespace storm::raw_texture
