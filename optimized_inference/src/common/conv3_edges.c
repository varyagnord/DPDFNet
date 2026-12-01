#include <immintrin.h>

// Preserve original speculative fringe arithmetic and VEX operand order.
// Both forms can contribute MXCSR flags even when a lane is blended away.
static inline __m256 edge_step(__m256 sum, __m256 values, float coefficient,
                              __m256 fma_mask, __m256 valid, int right) {
    __m256 weight = _mm256_set1_ps(coefficient);
    __m256 fused = weight;
    __m256 separate;
    __asm__ volatile("vfmadd132ps %2, %1, %0" : "+v"(fused) : "v"(sum), "v"(values));
    if (right)
        __asm__ volatile("vmulps %2, %1, %0" : "=v"(separate) : "v"(values), "v"(weight));
    else
        __asm__ volatile("vmulps %2, %1, %0" : "=v"(separate) : "v"(weight), "v"(values));
    __asm__ volatile("vaddps %2, %1, %0" : "+v"(separate) : "v"(separate), "v"(sum));
    return _mm256_blendv_ps(sum, _mm256_blendv_ps(separate, fused, fma_mask), valid);
}

void dpdf_conv3_edges(
        float *out, const float *input, const float *weights, float bias, int rows, int width) {
    const __m256 all = _mm256_castsi256_ps(_mm256_set1_epi32(-1));
    const __m256 zero = _mm256_setzero_ps();
    const __m256 lane0 = _mm256_castsi256_ps(_mm256_setr_epi32(-1, 0, 0, 0, 0, 0, 0, 0));
    const __m256 skip0 = _mm256_castsi256_ps(_mm256_setr_epi32(0, -1, -1, -1, -1, -1, -1, -1));
    const __m256 skip7 = _mm256_castsi256_ps(_mm256_setr_epi32(-1, -1, -1, -1, -1, -1, -1, 0));
    const __m256i previous = _mm256_setr_epi32(7, 0, 1, 2, 3, 4, 5, 6);
    const __m256i next = _mm256_setr_epi32(1, 2, 3, 4, 5, 6, 7, 0);

    __m256 first = _mm256_set1_ps(bias);
    for (int row = 0; row < rows; ++row) {
        const float *x = input + row * width;
        const float *w = weights + row * 3;
        __m256 center = _mm256_loadu_ps(x);
        first = edge_step(first, _mm256_permutevar8x32_ps(center, previous), w[0], all, skip0, 0);
        first = edge_step(first, center, w[1], all, all, 0);
        first = edge_step(first, _mm256_loadu_ps(x + 1), w[2], all, all, 0);
    }
    _mm256_storeu_ps(out, first);

    __m256 last = _mm256_set1_ps(bias);
    for (int row = 0; row < rows; ++row) {
        const float *x = input + row * width + width - 8;
        const float *w = weights + row * 3;
        __m256 center = _mm256_loadu_ps(x);
        last = edge_step(last, _mm256_loadu_ps(x - 1), w[0], lane0, all, 1);
        last = edge_step(last, center, w[1], all, all, 1);
        last = edge_step(last, _mm256_permutevar8x32_ps(center, next), w[2], zero, skip7, 1);
    }
    _mm256_storeu_ps(out + width - 8, last);
}
