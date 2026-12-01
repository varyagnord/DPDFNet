#ifndef DPDF_INT8_MATRIX_H
#define DPDF_INT8_MATRIX_H
#include "internal.h"

typedef void (*dpdf_qaffine_impl)(const dpdf_qmatrix *,const float *,const float *,float *,int);
typedef void (*dpdf_qpair_impl)(const dpdf_qmatrix *,const dpdf_qmatrix *,const float *,
                               const float *,const float *,float *,float *,int);

struct dpdf_qmatrix {
    int k,n;
    int8_t *packed;
    void *packed_allocation;
    float *scale;
    int32_t *sum;
    dpdf_qaffine_impl affine;
    dpdf_qpair_impl pair;
};

int dpdf_has_avx_vnni(void);
#ifdef DPDF_MODEL8_K256_STRIPE
dpdf_qmatrix *dpdf_qcreate_gru256(const float *);
void dpdf_qaffine256_stripe_row_avx2(const dpdf_qmatrix *,const float *,const float *,float *,int);
#ifdef DPDF_HAS_AVX_VNNI
void dpdf_qaffine256_stripe_row_vnni(const dpdf_qmatrix *,const float *,const float *,float *,int);
#endif
#ifdef DPDF_HAS_K256_EVEX
void dpdf_qaffine256_stripe_row_evex(const dpdf_qmatrix *,const float *,const float *,float *,int);
#endif
#endif


#ifdef DPDF_LAB_WIDE_PAIR
typedef void (*dpdf_qpair192_impl)(const dpdf_qpair192 *, const float *, const float *, const float *,
                                   float *, float *, int);
struct dpdf_qpair192 {
    dpdf_qpair192_impl transform;
    float scales[2][192];
    int32_t sums[2][192];
    _Alignas(64) int8_t weights[2 * 64 * 192];
};
void dpdf_qpair192_avx2_quant(const dpdf_qpair192 *, const float *, const float *, const float *,
                            float *, float *, int);
#ifdef DPDF_HAS_AVX_VNNI
void dpdf_qpair192_vnni_quant(const dpdf_qpair192 *, const float *, const float *, const float *,
                            float *, float *, int);
#endif
#endif
void dpdf_qaffine_avx2(const dpdf_qmatrix *,const float *,const float *,float *,int);
void dpdf_qaffine_pair_avx2(const dpdf_qmatrix *,const dpdf_qmatrix *,const float *,
                          const float *,const float *,float *,float *,int);
#ifdef DPDF_HAS_AVX_VNNI
int dpdf_qaffine_cm64_vnni(const dpdf_qmatrix *,const float *,const float *,float *,int);
void dpdf_qaffine_vnni(const dpdf_qmatrix *,const float *,const float *,float *,int);
void dpdf_qaffine_pair_vnni(const dpdf_qmatrix *,const dpdf_qmatrix *,const float *,
                          const float *,const float *,float *,float *,int);
#endif
#endif
