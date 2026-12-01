/* Only the ten single-row model-8 GRU projections own this pack. Each K4
 * group contains all 64 output channels in consecutive 4-byte records.
 * Activation values <=254 and |weight|<=63 keep adjacent pairs in int16
 * and the entire signed dot product in int32. */
typedef void k256_dot(const int8_t *,const int8_t *,const int32_t *,
                      const float *,const float *,float *,float,int,int);
#ifdef DPDF_INT8_VNNI
extern k256_dot dpdf_qaffine256_stripe_vnni;
#define K256_DOT dpdf_qaffine256_stripe_vnni
#define K256_ROW dpdf_qaffine256_stripe_row_vnni
#else
extern k256_dot dpdf_qaffine256_stripe_avx2;
#define K256_DOT dpdf_qaffine256_stripe_avx2
#define K256_ROW dpdf_qaffine256_stripe_row_avx2
#ifdef DPDF_HAS_K256_EVEX
extern k256_dot dpdf_qaffine256_stripe_evex;
#endif
#endif

void dpdf_qaffine256_stripe_protected(const dpdf_qmatrix *,const float *,const float *,float *,int);
#ifndef DPDF_INT8_VNNI
static __attribute__((noinline)) void k256_protected_row(const dpdf_qmatrix *q,
        const int8_t *activation,const float *bias,float *output,float scale,int point)
{
    const __m256i zero_point=_mm256_set1_epi32(-point);
    const __m256 input_scale=_mm256_set1_ps(scale);
    for (int c=0;c<768;c+=8) {
        const int8_t *weights=q->packed+(c/64)*16384+(c%64)*4;
        __m256i result=_mm256_setzero_si256();
        for (int k=0;k<256;k+=4) {
            int32_t bytes;
            memcpy(&bytes,activation+k,sizeof(bytes));
            const __m256i input=_mm256_set1_epi32(bytes);
            const __m256i w=_mm256_loadu_si256((const __m256i *)(weights+k*64));
            result=DPDF_DOT4(result,input,w);
        }
        const __m256i sum=_mm256_loadu_si256((const __m256i *)(q->sum+c));
        const __m256 value=_mm256_cvtepi32_ps(_mm256_add_epi32(result,_mm256_mullo_epi32(sum,zero_point)));
        const __m256 out_scale=_mm256_mul_ps(input_scale,_mm256_loadu_ps(q->scale+c));
        _mm256_storeu_ps(output+c,_mm256_fmadd_ps(value,out_scale,_mm256_loadu_ps(bias+c)));
    }
}

void dpdf_qaffine256_stripe_protected(const dpdf_qmatrix *q,const float *x,const float *bias,float *y,int rows)
{
    for (int row=0;row<rows;++row) {
        int8_t activation[512];
        float scale;
        int point;
        quantize(x+row*q->k,activation,q->k,&scale,&point);
        k256_protected_row(q,activation,bias,y+row*q->n,scale,point);
    }
}
#endif

static inline __attribute__((always_inline)) void k256_stripe_apply(k256_dot *dot,
        const dpdf_qmatrix *q,const float *x,const float *bias,float *y,int rows)
{
    if ((_mm_getcsr()&_MM_MASK_MASK)!=_MM_MASK_MASK) {
        dpdf_qaffine256_stripe_protected(q,x,bias,y,rows);
        return;
    }
    for (int row=0;row<rows;++row) {
        int8_t activation[256];
        float scale;
        int point;
        quantize(x+row*256,activation,256,&scale,&point);
        dot(activation,q->packed,q->sum,q->scale,bias,y+row*768,scale,point,12);
    }
}

void K256_ROW(const dpdf_qmatrix *q,const float *x,const float *bias,float *y,int rows)
{
    k256_stripe_apply(K256_DOT,q,x,bias,y,rows);
}

#if defined(DPDF_HAS_K256_EVEX) && !defined(DPDF_INT8_VNNI)
void dpdf_qaffine256_stripe_row_evex(const dpdf_qmatrix *q,const float *x,const float *bias,float *y,int rows)
{
    k256_stripe_apply(dpdf_qaffine256_stripe_evex,q,x,bias,y,rows);
}
#endif
#undef K256_DOT
#undef K256_ROW
