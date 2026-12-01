#ifndef DPDF_DEPTHWISE_PROBE_LEAVES_H
#define DPDF_DEPTHWISE_PROBE_LEAVES_H

#include <immintrin.h>

#define ORDERED(name, type, code) \
    static inline type name(type left, type right) { \
        type result; \
        __asm__(code " {%2,%1,%0|%0,%1,%2}" : "=v"(result) : "v"(left), "v"(right)); \
        return result; \
    }

ORDERED(mul8,__m256,"vmulps")
ORDERED(add8,__m256,"vaddps")
ORDERED(mulscalar,__m128,"vmulss")
ORDERED(addscalar,__m128,"vaddss")

static inline float depth_edge(const float *row, const float *weight,
                               float initial, int first, int width)
{
    __m128 sum = _mm_set_ss(initial);
    if (first >= 0 && first < width)
        sum = addscalar(mulscalar(_mm_set_ss(row[first]),_mm_set_ss(weight[0])),sum);
    if (first+1 >= 0 && first+1 < width)
        sum = addscalar(sum,mulscalar(_mm_set_ss(row[first+1]),_mm_set_ss(weight[1])));
    if (first+2 >= 0 && first+2 < width)
        sum = addscalar(sum,mulscalar(_mm_set_ss(row[first+2]),_mm_set_ss(weight[2])));
    return _mm_cvtss_f32(sum);
}

static inline void depth8_stride2(const float *p,float *out,__m256 initial,
                                  __m256 w0,__m256 w1,__m256 w2)
{
    const __m256 a = _mm256_loadu_ps(p);
    const __m256 b = _mm256_loadu_ps(p+8);
    const __m256 even = _mm256_castpd_ps(_mm256_permute4x64_pd(
        _mm256_castps_pd(_mm256_shuffle_ps(a,b,_MM_SHUFFLE(2,0,2,0))),_MM_SHUFFLE(3,1,2,0)));
    const __m256 odd = _mm256_castpd_ps(_mm256_permute4x64_pd(
        _mm256_castps_pd(_mm256_shuffle_ps(a,b,_MM_SHUFFLE(3,1,3,1))),_MM_SHUFFLE(3,1,2,0)));
    const __m256 shifted = _mm256_permutevar8x32_ps(even,_mm256_setr_epi32(1,2,3,4,5,6,7,0));
    const __m256 next = _mm256_blend_ps(shifted,_mm256_broadcast_ss(p+16),0x80);
    __m256 sum = add8(mul8(w0,even),initial);
    sum = add8(mul8(w1,odd),sum);
    _mm256_storeu_ps(out,add8(mul8(w2,next),sum));
}

#define SHUFFLE_TAP8(a,b,c,index,mask_b,mask_c) \
    _mm256_blend_ps(_mm256_blend_ps( \
        _mm256_permutevar8x32_ps((a),(index)), \
        _mm256_permutevar8x32_ps((b),(index)), mask_b), \
        _mm256_permutevar8x32_ps((c),(index)), mask_c)

static inline void depth8_stride3(const float *p,float *out,__m256 initial,
                                  __m256 w0,__m256 w1,__m256 w2)
{
    const __m256 a = _mm256_loadu_ps(p), b = _mm256_loadu_ps(p+8), c = _mm256_loadu_ps(p+16);
    const __m256i i0 = _mm256_setr_epi32(0,3,6,1,4,7,2,5);
    const __m256i i1 = _mm256_setr_epi32(1,4,7,2,5,0,3,6);
    const __m256i i2 = _mm256_setr_epi32(2,5,0,3,6,1,4,7);
    const __m256 t0 = SHUFFLE_TAP8(a,b,c,i0,0x38,0xc0);
    const __m256 t1 = SHUFFLE_TAP8(a,b,c,i1,0x18,0xe0);
    const __m256 t2 = SHUFFLE_TAP8(a,b,c,i2,0x1c,0xe0);
    __m256 sum = add8(mul8(w0,t0),initial);
    sum = add8(sum,mul8(w1,t1));
    _mm256_storeu_ps(out,add8(sum,mul8(w2,t2)));
}

/* The preceding vector block may share one or more positions with the
 * fringe. Only its new positions are written. Use the original scalar
 * operand precedence for all retained tail lanes. */
static inline void store_fringe8(float *out,int carry,__m256 initial,
                                  __m256 w0,__m256 w1,__m256 w2,
                                  __m256 t0,__m256 t1,__m256 t2)
{
    const __m256i slots = _mm256_setr_epi32(0,1,2,3,4,5,6,7);
    const __m256i write = _mm256_cmpgt_epi32(slots,_mm256_set1_epi32(carry-1));
    __m256 sum = add8(mul8(t0,w0),initial);
    sum = add8(sum,mul8(t1,w1));
    sum = add8(sum,mul8(t2,w2));
    _mm256_maskstore_ps(out,write,sum);
}

static inline void fringe8_stride2(const float *p,float *out,int carry,
                                       __m256 initial,__m256 w0,__m256 w1,__m256 w2)
{

    const __m256 a = _mm256_loadu_ps(p);
    const __m256 b = _mm256_loadu_ps(p+8);
    const __m256 even = _mm256_castpd_ps(_mm256_permute4x64_pd(
        _mm256_castps_pd(_mm256_shuffle_ps(a,b,_MM_SHUFFLE(2,0,2,0))),_MM_SHUFFLE(3,1,2,0)));
    const __m256 odd = _mm256_castpd_ps(_mm256_permute4x64_pd(
        _mm256_castps_pd(_mm256_shuffle_ps(a,b,_MM_SHUFFLE(3,1,3,1))),_MM_SHUFFLE(3,1,2,0)));
    const __m256 shifted = _mm256_permutevar8x32_ps(even,_mm256_setr_epi32(1,2,3,4,5,6,7,0));
    const __m256 next = _mm256_blend_ps(shifted,_mm256_broadcast_ss(p+16),0x80);
    store_fringe8(out,carry,initial,w0,w1,w2,even,odd,next);
}

static inline void fringe8_stride3(const float *p,float *out,int carry,
                                       __m256 initial,__m256 w0,__m256 w1,__m256 w2)
{

    const __m256 a = _mm256_loadu_ps(p), b = _mm256_loadu_ps(p+8), c = _mm256_loadu_ps(p+16);
    const __m256i i0 = _mm256_setr_epi32(0,3,6,1,4,7,2,5);
    const __m256i i1 = _mm256_setr_epi32(1,4,7,2,5,0,3,6);
    const __m256i i2 = _mm256_setr_epi32(2,5,0,3,6,1,4,7);
    const __m256 t0 = SHUFFLE_TAP8(a,b,c,i0,0x38,0xc0);
    const __m256 t1 = SHUFFLE_TAP8(a,b,c,i1,0x18,0xe0);
    const __m256 t2 = SHUFFLE_TAP8(a,b,c,i2,0x1c,0xe0);
    store_fringe8(out,carry,initial,w0,w1,w2,t0,t1,t2);
}
#endif
