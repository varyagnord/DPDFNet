#include "depthwise_taps.h"

ORDERED(mul16,__m512,"vmulps")
ORDERED(add16,__m512,"vaddps")

#define STREAM(FIRST,STEP) _mm512_setr_epi32( \
    (FIRST),(FIRST)+(STEP),(FIRST)+2*(STEP),(FIRST)+3*(STEP), \
    (FIRST)+4*(STEP),(FIRST)+5*(STEP),(FIRST)+6*(STEP),(FIRST)+7*(STEP), \
    (FIRST)+8*(STEP),(FIRST)+9*(STEP),(FIRST)+10*(STEP),(FIRST)+11*(STEP), \
    (FIRST)+12*(STEP),(FIRST)+13*(STEP),(FIRST)+14*(STEP),(FIRST)+15*(STEP))

static inline void depth16_stride2(const float *p,float *out,__m512 initial,
                                    __m512 w0,__m512 w1,__m512 w2)
{
    const __m512 a = _mm512_loadu_ps(p), b = _mm512_loadu_ps(p+16);
    const __m512 t0 = _mm512_permutex2var_ps(a,STREAM(0,2),b);
    const __m512 t1 = _mm512_permutex2var_ps(a,STREAM(1,2),b);
    const __m512 t2 = _mm512_permutex2var_ps(t0,STREAM(1,1),_mm512_set1_ps(p[32]));
    __m512 sum = add16(mul16(w0,t0),initial);
    sum = add16(mul16(w1,t1),sum);
    _mm512_storeu_ps(out,add16(mul16(w2,t2),sum));
}

static inline __m512 tap16(__m512 a,__m512 b,__m512 c,__m512i slots,__mmask16 upper)
{
    __m512 combined = _mm512_permutex2var_ps(a,slots,b);
    return _mm512_mask_permutexvar_ps(combined,upper,slots,c);
}

static inline void depth16_stride3(const float *p,float *out,__m512 initial,
                                    __m512 w0,__m512 w1,__m512 w2)
{
    const __m512 a = _mm512_loadu_ps(p), b = _mm512_loadu_ps(p+16), c = _mm512_loadu_ps(p+32);
    const __m512 t0 = tap16(a,b,c,STREAM(0,3),0xf800);
    const __m512 t1 = tap16(a,b,c,STREAM(1,3),0xf800);
    const __m512 t2 = tap16(a,b,c,STREAM(2,3),0xfc00);
    __m512 sum = add16(mul16(w0,t0),initial);
    sum = add16(sum,mul16(w1,t1));
    _mm512_storeu_ps(out,add16(sum,mul16(w2,t2)));
}

#define KERNEL(NAME, STRIDE, BODY, TAIL, FRINGE) \
static void NAME(const float *x,const float *w,const float *bias,float *y, \
                 int ci,int wi,int co,int wo) { \
    const int multiplier = co / ci; \
    int end = (wi-2) / (STRIDE) + 1; \
    if (end > wo) end = wo; \
    for (int ic = 0, oc = 0; ic < ci; ++ic) \
    for (int copy = 0; copy < multiplier; ++copy, ++oc) { \
        const float *row = x + ic*wi; \
        const float *weights = w + 3*oc; \
        float *output = y + oc*wo; \
        const float b = bias ? bias[oc] : 0.0f; \
        const __m512 initial = _mm512_set1_ps(b); \
        const __m512 w0 = _mm512_set1_ps(weights[0]); \
        const __m512 w1 = _mm512_set1_ps(weights[1]); \
        const __m512 w2 = _mm512_set1_ps(weights[2]); \
        output[0] = depth_edge(row,weights,b,-1,wi); \
        int ow = 1; \
        for (; ow+15 < end; ow += 16) BODY(row+ow*(STRIDE)-1,output+ow,initial,w0,w1,w2); \
        if (ow+7 < end) { \
            TAIL(row+ow*(STRIDE)-1,output+ow,_mm256_set1_ps(b), \
                 _mm256_set1_ps(weights[0]),_mm256_set1_ps(weights[1]),_mm256_set1_ps(weights[2])); \
            ow += 8; \
        } \
        if (ow < end && end > 8) { \
            const int start = end - 8; \
            FRINGE(row+start*(STRIDE)-1,output+start,ow-start,_mm256_set1_ps(b), \
                    _mm256_set1_ps(weights[0]),_mm256_set1_ps(weights[1]),_mm256_set1_ps(weights[2])); \
            ow = end; \
        } \
        for (; ow < wo; ++ow) \
            output[ow] = depth_edge(row,weights,b,ow*(STRIDE)-1,wi); \
    } \
}
KERNEL(wide2,2,depth16_stride2,depth8_stride2,fringe8_stride2)
KERNEL(wide3,3,depth16_stride3,depth8_stride3,fringe8_stride3)

void dpdf_depthwise_taps_wide(const float *x,const float *w,const float *b,float *y,
                int ci,int wi,int co,int wo,int stride)
{
    if (stride == 2) wide2(x,w,b,y,ci,wi,co,wo);
    else wide3(x,w,b,y,ci,wi,co,wo);
}
