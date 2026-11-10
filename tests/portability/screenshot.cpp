#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "screenshot.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STBI_ONLY_TGA
#include <stb_image.h>

#include <chrono>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>

namespace
{
using namespace storm::screenshot;

struct TempDirectory
{
    std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("storm-screenshots-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    TempDirectory()
    {
        std::filesystem::create_directory(path);
    }

    ~TempDirectory()
    {
        std::filesystem::remove_all(path);
    }
};

std::string utf8(const std::filesystem::path &path)
{
    const auto value = path.u8string();
    return {value.begin(), value.end()};
}

Image load(const std::filesystem::path &path)
{
    std::ifstream file(path, std::ios::binary);
    REQUIRE(file.good());
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    int width = 0, height = 0, channels = 0;
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, 3),
        stbi_image_free);
    REQUIRE(pixels);
    return {width, height, {pixels.get(), pixels.get() + width * height * 3}};
}
}

TEST_CASE("Screenshot requests validate paths and dimensions", "[screenshots]")
{
    CHECK_THROWS_AS(makeRequest("", 0, 0), std::invalid_argument);
    CHECK_THROWS_AS(makeRequest(std::string("rank\0.jpg", 9), 0, 0), std::invalid_argument);
    CHECK_THROWS_AS(makeRequest("rank.jpg", -1, 0), std::invalid_argument);
    CHECK_THROWS_AS(makeRequest("rank.jpg", 0, -1), std::invalid_argument);
    CHECK_THROWS_AS(makeRequest("rank.dds", 0, 0), std::invalid_argument);
    CHECK_THROWS_AS(makeRequest("rank.jpg", 65536, 1), std::invalid_argument);
    CHECK_THROWS_AS(makeRequest("rank.png", std::numeric_limits<int>::max(), 2), std::invalid_argument);
    CHECK_NOTHROW(makeRequest("rank.JPEG", 0, 0));
#ifndef _WIN32
    CHECK(makeRequest("RESOURCE\\Textures\\Ranks\\profile\\Rank1.jpg", 0, 0).path ==
          "RESOURCE/Textures/Ranks/profile/Rank1.jpg");
#endif
}

TEST_CASE("Lossless screenshots preserve dimensions, RGB order, and vertical orientation", "[screenshots]")
{
    const TempDirectory temp;
    const Image image{2, 2, {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255}};
    for (const auto *extension : {".png", ".bmp", ".tga"})
    {
        const auto path = temp.path / "profile" / (std::string("Rank1") + extension);
        save(image, makeRequest(utf8(path), 0, 0));
        const auto decoded = load(path);
        CHECK(decoded.width == image.width);
        CHECK(decoded.height == image.height);
        CHECK(decoded.rgb == image.rgb);
    }
}

TEST_CASE("JPEG screenshots use requested dimensions and preserve colors", "[screenshots]")
{
    const TempDirectory temp;
    Image image{16, 16, std::vector<uint8_t>(16 * 16 * 3)};
    for (size_t i = 0; i < image.rgb.size(); i += 3)
    {
        image.rgb[i] = 220;
        image.rgb[i + 1] = 40;
        image.rgb[i + 2] = 70;
    }
    for (const auto dimensions : {std::pair{0, 0}, std::pair{7, 5}, std::pair{0, 6}, std::pair{8, 0}})
    {
        const auto path = temp.path / "nested" / "Rank1.jpg";
        save(image, makeRequest(utf8(path), dimensions.first, dimensions.second));
        const auto decoded = load(path);
        const auto textureImage = loadJpeg(path);
        CHECK(textureImage.width == decoded.width);
        CHECK(textureImage.height == decoded.height);
        CHECK(textureImage.rgb == decoded.rgb);
        CHECK(decoded.width == (dimensions.first ? dimensions.first : image.width));
        CHECK(decoded.height == (dimensions.second ? dimensions.second : image.height));
        for (size_t i = 0; i < decoded.rgb.size(); ++i)
            REQUIRE(std::abs(static_cast<int>(decoded.rgb[i]) - image.rgb[i % 3]) <= 4);
    }
}

TEST_CASE("Screenshots support UTF-8 filenames and report output failures", "[screenshots]")
{
    const TempDirectory temp;
    const Image image{1, 1, {12, 34, 56}};
    const auto path = temp.path / std::filesystem::u8path("\xd0\x9f\xd1\x80\xd0\xbe\xd1\x84\xd0\xb8\xd0\xbb\xd1\x8c") / "Rank1.png";
    save(image, makeRequest(utf8(path), 0, 0));
    CHECK(load(path).rgb == image.rgb);
    CHECK_THROWS_AS(save(Image{2, 2, {}}, makeRequest(utf8(path), 0, 0)), std::invalid_argument);

    const auto blocker = temp.path / "file";
    std::ofstream(blocker).put('x');
    CHECK_THROWS_AS(save(image, makeRequest(utf8(blocker / "rank.jpg"), 0, 0)), std::filesystem::filesystem_error);
    std::filesystem::create_directory(temp.path / "directory.jpg");
    CHECK_THROWS_AS(save(image, makeRequest(utf8(temp.path / "directory.jpg"), 0, 0)), std::runtime_error);
    CHECK_THROWS_AS(loadJpeg(temp.path / "missing.jpg"), std::runtime_error);
    CHECK_THROWS_AS(loadJpeg(blocker), std::runtime_error);
}
