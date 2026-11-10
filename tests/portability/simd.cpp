#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "math3d.h"
#include "math_inlines.h"
#include "sse.h"

#include <array>
#include <cfenv>
#include <cmath>
#include <limits>

namespace
{
class RoundingMode
{
  public:
    explicit RoundingMode(int mode) : previous_(std::fegetround())
    {
        REQUIRE(std::fesetround(mode) == 0);
    }

    ~RoundingMode()
    {
        std::fesetround(previous_);
    }

  private:
    int previous_;
};
}

TEST_CASE("Float conversions preserve SSE rounding semantics", "[simd]")
{
    const RoundingMode rounding(FE_TONEAREST);
    const std::array<float, 13> values{
        -3.5f, -2.5f, -1.5f, -0.5f, -0.0f, 0.0f, 0.5f, 1.5f, 2.5f, 3.5f, 4.25f, -4.25f, 1000.75f};
    for (const auto value : values)
    {
        INFO("value = " << value);
        CHECK(fftol(value) == static_cast<int32_t>(std::trunc(value)));
        CHECK(fftoi(value) == static_cast<int32_t>(std::nearbyint(value)));
        CHECK(ftoi(value) == fftoi(value));
        // These legacy helpers round after adding an offset; they are not std::floor/std::ceil.
        CHECK(ffloor(value) == static_cast<int32_t>(std::nearbyint(value - 0.5f)));
        CHECK(fceil(value) == static_cast<int32_t>(std::nearbyint(value + 0.5f)));
    }
}

TEST_CASE("Float conversions respect the active rounding mode", "[simd]")
{
    for (const auto mode : {FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO})
    {
        const RoundingMode rounding(mode);
        for (volatile float value : {-2.75f, -0.25f, 0.25f, 2.75f})
        {
            CHECK(fftoi(value) == static_cast<int32_t>(std::nearbyint(value)));
            CHECK(ftoi(value) == fftoi(value));
            CHECK(fftol(value) == static_cast<int32_t>(std::trunc(value)));
        }
    }
}

TEST_CASE("Float conversions preserve the SSE invalid-result sentinel", "[simd]")
{
    const RoundingMode rounding(FE_TONEAREST);
    const auto invalid = std::numeric_limits<int32_t>::min();
    for (volatile float value : {std::numeric_limits<float>::quiet_NaN(),
                                std::numeric_limits<float>::infinity(),
                                -std::numeric_limits<float>::infinity(), 2147483648.0f, -4294967296.0f})
    {
        CHECK(fftol(value) == invalid);
        CHECK(fftoi(value) == invalid);
        CHECK(ftoi(value) == invalid);
    }
    CHECK(fftol(-2147483648.0f) == invalid);
    CHECK(fftoi(2147483520.0f) == 2147483520);
}

TEST_CASE("Sea SIMD gather and scatter preserve lane order", "[simd][sea]")
{
    std::array<float, 4> input{-2.0f, 0.0f, 3.25f, 100.0f};
    std::array<float, 4> output{};
    __m128 packed;
    SSE_GatherFourFloats(&input[0], &input[1], &input[2], &input[3], &packed);
    SSE_ScatterFourFloats(&output[0], &output[1], &output[2], &output[3], packed);
    CHECK(output == input);

    GatherFourFloats(&input[0], &input[1], &input[2], &input[3], &packed);
    ScatterFourFloats(&output[0], &output[1], &output[2], &output[3], packed);
    CHECK(output == input);
}

TEST_CASE("Sea SIMD normalization preserves wave normals", "[simd][sea]")
{
    alignas(16) const float x[4]{3.0f, 0.0f, -2.0f, 1.0f};
    alignas(16) const float y[4]{4.0f, 2.0f, 3.0f, 1.0f};
    alignas(16) const float z[4]{0.0f, -2.0f, 6.0f, 1.0f};
    __m128 nx, ny, nz;
    SSE_Normalise(_mm_load_ps(x), _mm_load_ps(y), _mm_load_ps(z), &nx, &ny, &nz);
    alignas(16) float outX[4], outY[4], outZ[4];
    _mm_store_ps(outX, nx);
    _mm_store_ps(outY, ny);
    _mm_store_ps(outZ, nz);
    for (size_t i = 0; i < 4; ++i)
    {
        const auto length = std::sqrt(x[i] * x[i] + y[i] * y[i] + z[i] * z[i]);
        CHECK(outX[i] == Approx(x[i] / length).margin(0.001f));
        CHECK(outY[i] == Approx(y[i] / length).margin(0.001f));
        CHECK(outZ[i] == Approx(z[i] / length).margin(0.001f));
    }
}

TEST_CASE("SIMD matrix blending preserves weighted components", "[simd][model]")
{
    alignas(16) const float first[4]{1.0f, -2.0f, 3.0f, 10.0f};
    alignas(16) const float second[4]{5.0f, 6.0f, -1.0f, 2.0f};
    alignas(16) float result[4];
    _mm_store_ps(result, _mm_add_ps(_mm_mul_ps(_mm_load_ps(first), _mm_set1_ps(0.25f)),
                                  _mm_mul_ps(_mm_load_ps(second), _mm_set1_ps(0.75f))));
    for (size_t i = 0; i < 4; ++i)
        CHECK(result[i] == Approx(first[i] * 0.25f + second[i] * 0.75f));
}
