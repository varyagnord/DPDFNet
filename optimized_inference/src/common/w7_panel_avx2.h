#ifndef DPDF_W7_PANEL_AVX2_H
#define DPDF_W7_PANEL_AVX2_H

#include <immintrin.h>
#include <stddef.h>
#include <stdint.h>

enum { W7_PANEL_LANES = 8, W7_LIMIT = 63 };

static inline int w7_masked_fp(void)
{
    return (_mm_getcsr() & _MM_MASK_MASK) == _MM_MASK_MASK;
}

/* Maxima are absolute FP32 encodings. This scan cannot change FP flags. */
static inline int w7_scan_panel(const float *source, size_t row_step, int k,
                                uint32_t *maxima)
{
    const __m256i signless = _mm256_set1_epi32(0x7fffffff);
    const __m256i largest_finite = _mm256_set1_epi32(0x7f7fffff);
    const __m256i smallest_normal = _mm256_set1_epi32(0x00800000);
    /* 63 * FLT_MIN as binary32. Scales below FLT_MIN use the scalar path. */
    const __m256i min_normal_scale_input = _mm256_set1_epi32(0x037c0000);
    const __m256i zero = _mm256_setzero_si256();
    __m256i largest = zero;
    __m256i invalid = zero;
    for (int row = 0; row < k; ++row) {
        const __m256 input = _mm256_loadu_ps(source + (size_t)row * row_step);
        const __m256i mag = _mm256_and_si256(_mm256_castps_si256(input), signless);
        const __m256i nonzero = _mm256_cmpgt_epi32(mag, zero);
        const __m256i is_subnormal = _mm256_and_si256(nonzero, _mm256_cmpgt_epi32(smallest_normal, mag));
        const __m256i is_nonfinite = _mm256_cmpgt_epi32(mag, largest_finite);
        invalid = _mm256_or_si256(invalid, _mm256_or_si256(is_subnormal, is_nonfinite));
        largest = _mm256_max_epu32(largest, mag);
    }
    const __m256i nonzero = _mm256_cmpgt_epi32(largest, zero);
    const __m256i scale_too_small =
        _mm256_and_si256(nonzero, _mm256_cmpgt_epi32(min_normal_scale_input, largest));
    if (_mm256_movemask_epi8(_mm256_or_si256(invalid, scale_too_small)))
        return 0;
    _mm256_storeu_si256((__m256i *)maxima, largest);
    return 1;
}

static inline __m256i w7_quantized_row(const float *input, __m256 scale)
{
    const __m256 divided = _mm256_div_ps(_mm256_loadu_ps(input), scale);
    const __m256 rounded = _mm256_round_ps(divided, _MM_FROUND_CUR_DIRECTION | _MM_FROUND_NO_EXC);
    const __m256i value = _mm256_cvttps_epi32(rounded);
    return _mm256_max_epi32(_mm256_set1_epi32(-W7_LIMIT),
                            _mm256_min_epi32(value, _mm256_set1_epi32(W7_LIMIT)));
}

static inline __m128i w7_narrow_row(__m256i words)
{
    const __m128i lo = _mm256_castsi256_si128(words);
    const __m128i hi = _mm256_extracti128_si256(words, 1);
    const __m128i halfwords = _mm_packs_epi32(lo, hi);
    return _mm_packs_epi16(halfwords, halfwords);
}

/* Output advances by packed_step for every four K rows. */
static inline void w7_pack_panel(const float *source, size_t row_step, int k,
                                 const uint32_t *maxima, int8_t *packed, size_t packed_step,
                                 float *scales, int32_t *sums)
{
    const __m256i zero = _mm256_setzero_si256();
    const __m256i in = _mm256_loadu_si256((const __m256i *)maxima);
    const __m256 divided = _mm256_div_ps(_mm256_castsi256_ps(in), _mm256_set1_ps((float)W7_LIMIT));
    const __m256 scale = _mm256_blendv_ps(divided, _mm256_set1_ps(1.0f),
                                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(in, zero)));
    _mm256_storeu_ps(scales, scale);
    __m256i sum = zero;
    for (int row = 0; row < k; row += 4) {
        const float *input = source + (size_t)row * row_step;
        int8_t *out = packed + (size_t)(row / 4) * packed_step;
        const __m256i q0 = w7_quantized_row(input, scale);
        const __m256i q1 = w7_quantized_row(input + row_step, scale);
        const __m256i q2 = w7_quantized_row(input + 2 * row_step, scale);
        const __m256i q3 = w7_quantized_row(input + 3 * row_step, scale);
        sum = _mm256_add_epi32(sum, _mm256_add_epi32(_mm256_add_epi32(q0, q1), _mm256_add_epi32(q2, q3)));
        const __m128i a = _mm_unpacklo_epi8(w7_narrow_row(q0), w7_narrow_row(q1));
        const __m128i b = _mm_unpacklo_epi8(w7_narrow_row(q2), w7_narrow_row(q3));
        _mm_storeu_si128((__m128i *)out, _mm_unpacklo_epi16(a, b));
        _mm_storeu_si128((__m128i *)(out + 16), _mm_unpackhi_epi16(a, b));
    }
    _mm256_storeu_si256((__m256i *)sums, sum);
}

#endif
