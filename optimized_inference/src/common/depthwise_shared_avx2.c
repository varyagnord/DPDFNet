#include "depthwise_taps.h"

/* The runtime contract has width >= 8 and 2/3 strides. The first and
 * final output vectors use scalar skip semantics wherever a tap is absent. */
#define KERNEL(NAME, STRIDE, BODY, FRINGE, STEP) \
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
        const __m256 initial = _mm256_set1_ps(b); \
        const __m256 w0 = _mm256_set1_ps(weights[0]); \
        const __m256 w1 = _mm256_set1_ps(weights[1]); \
        const __m256 w2 = _mm256_set1_ps(weights[2]); \
        output[0] = depth_edge(row,weights,b,-1,wi); \
        int ow = 1; \
        for (; ow+(STEP)-1 < end; ow += (STEP)) \
            BODY(row+ow*(STRIDE)-1,output+ow,initial,w0,w1,w2); \
        if (ow < end && end > 8) { \
            const int start = end - 8; \
            FRINGE(row+start*(STRIDE)-1,output+start,ow-start,initial,w0,w1,w2); \
            ow = end; \
        } \
        for (; ow < wo; ++ow) \
            output[ow] = depth_edge(row,weights,b,ow*(STRIDE)-1,wi); \
    } \
}
KERNEL(shared2,2,depth8_stride2,fringe8_stride2,8)
KERNEL(shared3,3,depth8_stride3,fringe8_stride3,8)

void dpdf_depthwise_taps_shared(const float *x,const float *w,const float *b,float *y,
                  int ci,int wi,int co,int wo,int stride)
{
    if (stride == 2) shared2(x,w,b,y,ci,wi,co,wo);
    else shared3(x,w,b,y,ci,wi,co,wo);
}
