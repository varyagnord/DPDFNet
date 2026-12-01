#ifndef DPDF_DEPTHWISE_NAN_GUARD_H
#define DPDF_DEPTHWISE_NAN_GUARD_H

#include <immintrin.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Inspect binary32 encodings without raising a floating-point exception. */
static inline int depthwise_has_nan(const float *value, size_t count)
{
    const __m256i magnitude = _mm256_set1_epi32(0x7fffffff);
    const __m256i infinity = _mm256_set1_epi32(0x7f800000);
    __m256i m0 = _mm256_setzero_si256(), m1 = m0, m2 = m0, m3 = m0;
    size_t i = 0;
    for (; i + 31 < count; i += 32) {
        const __m256i x0 = _mm256_loadu_si256((const __m256i *)(value+i));
        const __m256i x1 = _mm256_loadu_si256((const __m256i *)(value+i+8));
        const __m256i x2 = _mm256_loadu_si256((const __m256i *)(value+i+16));
        const __m256i x3 = _mm256_loadu_si256((const __m256i *)(value+i+24));
        m0 = _mm256_max_epi32(m0,_mm256_and_si256(magnitude,x0));
        m1 = _mm256_max_epi32(m1,_mm256_and_si256(magnitude,x1));
        m2 = _mm256_max_epi32(m2,_mm256_and_si256(magnitude,x2));
        m3 = _mm256_max_epi32(m3,_mm256_and_si256(magnitude,x3));
    }
    __m256i maximum = _mm256_max_epi32(_mm256_max_epi32(m0,m1),_mm256_max_epi32(m2,m3));
    for (; i + 7 < count; i += 8) {
        const __m256i x = _mm256_loadu_si256((const __m256i *)(value+i));
        maximum = _mm256_max_epi32(maximum,_mm256_and_si256(magnitude,x));
    }
    const __m256i nan = _mm256_cmpgt_epi32(maximum,infinity);
    if (!_mm256_testz_si256(nan,nan))
        return 1;
    for (; i < count; ++i) {
        uint32_t bits;
        memcpy(&bits,value+i,sizeof(bits));
        if ((bits & UINT32_C(0x7fffffff)) > UINT32_C(0x7f800000))
            return 1;
    }
    return 0;
}

/* Only the internal disjoint span contract permits a provisional output. */
static inline int depthwise_disjoint(const float *a,size_t a_count,const float *b,size_t b_count)
{
    const uintptr_t left = (uintptr_t)a, right = (uintptr_t)b;
    return left <= right ? right - left >= a_count*sizeof(float)
                         : left - right >= b_count*sizeof(float);
}

#endif
