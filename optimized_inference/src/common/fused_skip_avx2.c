#include <immintrin.h>
#include <stddef.h>

int dpdf_fused_skip_avx2(const float *x, const float *w, const float *b,
                    const float *skip, float *out, int channels, int width) {
    if (channels <= 0 || width < 8 || width % 8 ||
        (_mm_getcsr() & _MM_MASK_MASK) != _MM_MASK_MASK)
        return 0;
    const __m256 zero = _mm256_setzero_ps();
    for (int channel = 0; channel < channels; ++channel) {
        const size_t offset = (size_t)channel * width;
        const __m256 weight = _mm256_set1_ps(w[channel]);
        const __m256 bias = b ? _mm256_set1_ps(b[channel]) : zero;
        for (int column = 0; column < width; column += 8) {
            const size_t index = offset + column;
            __m256 projected = bias;
            // Match the ordered FMA of the reached full AVX2 convolution lanes.
            __asm__("vfmadd231ps %2, %1, %0"
                    : "+v"(projected) : "v"(weight), "m"(*(const __m256_u *)(x + index)));
            const __m256 rectified = _mm256_max_ps(projected, zero);
            const __m256 result = _mm256_add_ps(rectified, _mm256_loadu_ps(skip + index));
            _mm256_storeu_ps(out + index, result);
        }
    }
    return 1;
}
