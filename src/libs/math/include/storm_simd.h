#pragma once

#include <cstdint>
#include <limits>

#if defined(__aarch64__) || defined(_M_ARM64)
#include <sse2neon.h>
#else
#include <xmmintrin.h>
#endif

namespace storm::simd
{
inline int32_t preserve_invalid_conversion(float value, int32_t result)
{
#if defined(__aarch64__) || defined(_M_ARM64)
    // NEON saturates invalid conversions (and maps NaN to zero); SSE returns INT32_MIN.
    if (!(value >= -2147483648.0f && value < 2147483648.0f))
        return std::numeric_limits<int32_t>::min();
#endif
    return result;
}

inline int32_t truncate_to_int(float value)
{
    return preserve_invalid_conversion(value, _mm_cvttss_si32(_mm_load_ss(&value)));
}

inline int32_t round_to_int(float value)
{
    return preserve_invalid_conversion(value, _mm_cvtss_si32(_mm_load_ss(&value)));
}
}
