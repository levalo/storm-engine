#include "screenshot.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include <stb_image_resize2.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_TGA
#define STBI_ONLY_BMP
#include <stb_image.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace storm::screenshot
{
namespace
{
std::string extension(const std::filesystem::path &path)
{
    auto result = path.extension().string();
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

size_t imageBytes(int width, int height)
{
    if (width <= 0 || height <= 0 ||
        static_cast<uint64_t>(width) * static_cast<uint64_t>(height) > std::numeric_limits<int>::max() / 3)
        throw std::invalid_argument("Screenshot dimensions exceed the image codec's RGB buffer range");
    return static_cast<size_t>(width) * static_cast<size_t>(height) * 3;
}

void write(void *context, void *data, int size)
{
    static_cast<std::ofstream *>(context)->write(static_cast<const char *>(data), size);
}
}

Request makeRequest(std::string path, int width, int height)
{
    if (path.empty() || path.find('\0') != std::string::npos)
        throw std::invalid_argument("Screenshot path must be a non-empty filename");
    if (width < 0 || height < 0)
        throw std::invalid_argument("Screenshot dimensions must be zero or positive");
#ifndef _WIN32
    std::replace(path.begin(), path.end(), '\\', '/');
#endif
    Request request{std::filesystem::u8path(path), width, height};
    const auto ext = extension(request.path);
    if (ext != ".jpg" && ext != ".jpeg" && ext != ".png" && ext != ".bmp" && ext != ".tga")
        throw std::invalid_argument("Screenshot extension must be jpg, jpeg, png, bmp, or tga");
    imageBytes(width ? width : 1, height ? height : 1);
    if ((ext == ".jpg" || ext == ".jpeg" || ext == ".tga") && (width > 65535 || height > 65535))
        throw std::invalid_argument("Screenshot dimensions exceed the format's 16-bit size fields");
    return request;
}

void save(const Image &image, const Request &request)
{
    if (image.rgb.size() != imageBytes(image.width, image.height))
        throw std::invalid_argument("Screenshot RGB data does not match its dimensions");
    const auto utf8 = request.path.u8string();
    const auto checked = makeRequest(std::string(utf8.begin(), utf8.end()), request.width, request.height);
    const int width = checked.width ? checked.width : image.width;
    const int height = checked.height ? checked.height : image.height;
    const auto bytes = imageBytes(width, height);
    const auto ext = extension(checked.path);
    if ((ext == ".jpg" || ext == ".jpeg" || ext == ".tga") && (width > 65535 || height > 65535))
        throw std::invalid_argument("Screenshot dimensions exceed the format's 16-bit size fields");

    std::vector<uint8_t> resized;
    const auto *pixels = image.rgb.data();
    if (width != image.width || height != image.height)
    {
        resized.resize(bytes);
        if (!stbir_resize_uint8_linear(pixels, image.width, image.height, 0,
                                       resized.data(), width, height, 0, STBIR_RGB))
            throw std::runtime_error("Unable to resize screenshot");
        pixels = resized.data();
    }

    if (checked.path.has_parent_path())
        std::filesystem::create_directories(checked.path.parent_path());
    std::ofstream file(checked.path, std::ios::binary | std::ios::trunc);
    if (!file)
        throw std::runtime_error("Unable to open screenshot output");
    int encoded = 0;
    if (ext == ".jpg" || ext == ".jpeg")
        encoded = stbi_write_jpg_to_func(write, &file, width, height, 3, pixels, 95);
    else if (ext == ".png")
        encoded = stbi_write_png_to_func(write, &file, width, height, 3, pixels, width * 3);
    else if (ext == ".bmp")
        encoded = stbi_write_bmp_to_func(write, &file, width, height, 3, pixels);
    else if (ext == ".tga")
        encoded = stbi_write_tga_to_func(write, &file, width, height, 3, pixels);
    file.close();
    if (!encoded || !file)
        throw std::runtime_error("Unable to encode or write screenshot");
}

Image loadJpeg(const std::filesystem::path &path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        throw std::runtime_error("Unable to open rank screenshot texture");
    const auto size = file.tellg();
    if (size <= 0 || size > std::numeric_limits<int>::max())
        throw std::runtime_error("Invalid rank screenshot JPEG file size");
    file.seekg(0);
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    if (!file.read(reinterpret_cast<char *>(bytes.data()), size))
        throw std::runtime_error("Unable to read rank screenshot texture");
    int width = 0, height = 0, channels = 0;
    if (!stbi_info_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels))
        throw std::runtime_error("Invalid rank screenshot JPEG header");
    const auto count = imageBytes(width, height);
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, 3),
        stbi_image_free);
    if (!pixels)
        throw std::runtime_error("Unable to decode rank screenshot JPEG");
    return {width, height, {pixels.get(), pixels.get() + count}};
}
}
