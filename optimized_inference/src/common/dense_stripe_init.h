/* Fixed K256N768 constructor component. The public weight format stays FP32. */
#include <immintrin.h>
#include <stdint.h>
#include <stddef.h>

enum { K = 256, N = 768, Panel = 8, Tile = 64 };

static inline const float *weight_at(const float *weights,int row,int column)
{
    return weights+(column/Tile)*(K*Tile)+row*Tile+column%Tile;
}

static inline __m256i quantized(const float *source,__m256 scale)
{
    const __m256 divided=_mm256_div_ps(_mm256_loadu_ps(source),scale);
    const __m256 rounded=_mm256_round_ps(divided,_MM_FROUND_CUR_DIRECTION|_MM_FROUND_NO_EXC);
    const __m256i value=_mm256_cvttps_epi32(rounded);
    return _mm256_max_epi32(_mm256_set1_epi32(-63),_mm256_min_epi32(value,_mm256_set1_epi32(63)));
}

static inline __m128i narrow(__m256i words)
{
    const __m128i values=_mm_packs_epi32(_mm256_castsi256_si128(words),_mm256_extracti128_si256(words,1));
    return _mm_packs_epi16(values,values);
}

static int collect_dense_maxima(const float *weights,uint32_t maxima[N])
{
    const unsigned csr=_mm_getcsr();
    if ((csr&_MM_MASK_MASK)!=_MM_MASK_MASK)
        return 0;
    const __m256i mask=_mm256_set1_epi32(0x7fffffff);
    const __m256i largest_finite=_mm256_set1_epi32(0x7f7fffff);
    const __m256i smallest_normal=_mm256_set1_epi32(0x00800000);
    const __m256i minimum_ordinary_maximum=_mm256_set1_epi32(0x037c0000);
    const __m256i zero=_mm256_setzero_si256();
    for (int column=0;column<N;column+=Panel) {
        __m256i largest=zero,invalid=zero;
        for (int row=0;row<K;++row) {
            const __m256i value=_mm256_castps_si256(_mm256_loadu_ps(weight_at(weights,row,column)));
            const __m256i mag=_mm256_and_si256(value,mask);
            const __m256i subnormal=_mm256_and_si256(_mm256_cmpgt_epi32(mag,zero),
                                                      _mm256_cmpgt_epi32(smallest_normal,mag));
            invalid=_mm256_or_si256(invalid,_mm256_or_si256(subnormal,_mm256_cmpgt_epi32(mag,largest_finite)));
            largest=_mm256_max_epu32(largest,mag);
        }
        const __m256i too_small=_mm256_and_si256(_mm256_cmpgt_epi32(largest,zero),
                                                 _mm256_cmpgt_epi32(minimum_ordinary_maximum,largest));
        if (_mm256_movemask_epi8(_mm256_or_si256(invalid,too_small)))
            return 0;
        _mm256_store_si256((__m256i *)(maxima+column),largest);
    }
    return 1;
}

static void pack_dense_k256_avx2(const float *weights,const uint32_t maxima[N],
                                 int8_t *packed,float *scales,int32_t *sums)
{
    const __m256i zero=_mm256_setzero_si256();
    const __m256 scale_divisor=_mm256_set1_ps(63.0f);
    for (int column=0;column<N;column+=Panel) {
        const __m256i largest=_mm256_load_si256((const __m256i *)(maxima+column));
        const __m256 div=_mm256_div_ps(_mm256_castsi256_ps(largest),scale_divisor);
        const __m256 scale=_mm256_blendv_ps(div,_mm256_set1_ps(1.f),
                                            _mm256_castsi256_ps(_mm256_cmpeq_epi32(largest,zero)));
        _mm256_storeu_ps(scales+column,scale);
        __m256i sum=zero;
        int8_t *dst=packed+(column/Tile)*K*Tile+((column%Tile)/Panel)*32;
        for (int row=0;row<K;row+=4,dst+=Tile*4) {
            const __m256i q0=quantized(weight_at(weights,row+0,column),scale);
            const __m256i q1=quantized(weight_at(weights,row+1,column),scale);
            const __m256i q2=quantized(weight_at(weights,row+2,column),scale);
            const __m256i q3=quantized(weight_at(weights,row+3,column),scale);
            sum=_mm256_add_epi32(sum,_mm256_add_epi32(_mm256_add_epi32(q0,q1),_mm256_add_epi32(q2,q3)));
            const __m128i a=_mm_unpacklo_epi8(narrow(q0),narrow(q1));
            const __m128i b=_mm_unpacklo_epi8(narrow(q2),narrow(q3));
            _mm_storeu_si128((__m128i *)dst,_mm_unpacklo_epi16(a,b));
            _mm_storeu_si128((__m128i *)(dst+16),_mm_unpackhi_epi16(a,b));
        }
        _mm256_storeu_si256((__m256i *)(sums+column),sum);
    }
}
