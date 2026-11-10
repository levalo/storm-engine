#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct IDirect3DDevice9;
struct IDirect3DTexture9;

namespace storm::screenshot
{
struct Image
{
    int width;
    int height;
    std::vector<uint8_t> rgb;
};

struct Request
{
    std::filesystem::path path;
    int width;
    int height;
};

Request makeRequest(std::string path, int width, int height);
void save(const Image &image, const Request &request);
Image loadJpeg(const std::filesystem::path &path);
Image captureBackBuffer(IDirect3DDevice9 *device);
IDirect3DTexture9 *createTexture(IDirect3DDevice9 *device, const Image &image);
}
