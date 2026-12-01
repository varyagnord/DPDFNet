/* Final W7A8 packing and one-time dispatch for the quantized kernels. */
#include "internal.h"
#include <immintrin.h>
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "int8_matrix.h"
#ifdef DPDF_LAB_QPACK_W7_AVX2
#include "w7_pack_avx2.h"
#endif
void dpdf_qdestroy(dpdf_qmatrix *q) {
    if (q) { free(q->packed_allocation); free(q->scale); free(q->sum); free(q); }
}
#ifdef DPDF_LAB_WIDE_PAIR
/* Rows of 32 bytes retain the original N8 pack; 64 interleave two directions. */
static int pack_weights(const float *w, int k, int n, int8_t *packed, int stride,
                        float *scales, int32_t *sums,int gru256) {
#ifdef DPDF_LAB_QPACK_W7_AVX2
    if (!gru256 && stride==64 && pack_w7_avx2(w,k,n,packed,64,scales,sums))
        return 1;
#endif
    for (int c=0;c<n;++c) {
        float maximum=0;
        sums[c]=0;
        for (int j=0;j<k;++j) { if (!isfinite(w[j*n+c])) return 0; maximum=fmaxf(maximum,fabsf(w[j*n+c])); }
        float scale=maximum>0 ? maximum/63.0f : 1.0f; scales[c]=scale;
        for (int j=0;j<k;++j) {
            int v=(int)nearbyintf(w[j*n+c]/scale);
            if (v>63) v=63;
            if (v< -63) v= -63;
            /* Each vector contains four K entries for each of eight outputs. */
            size_t index=((c/8)*(k/4)+j/4)*stride;
            if (gru256) index=(c/64)*16384+(j/4)*256+((c/8)%8)*32;
            packed[index+(c%8)*4+j%4]=(int8_t)v;
            sums[c]+=v;
        }
    }
    return 1;
}
#endif
static dpdf_qmatrix *allocate_qmatrix(int k,int n,int gru256) {
    (void)gru256;
    dpdf_qmatrix *q=calloc(1,sizeof(*q)); if (!q) return NULL;
    q->k=k; q->n=n;
    q->affine=dpdf_qaffine_avx2; q->pair=dpdf_qaffine_pair_avx2;
#ifdef DPDF_HAS_AVX_VNNI
    if (dpdf_has_avx_vnni()) {
        q->affine=dpdf_qaffine_vnni; q->pair=dpdf_qaffine_pair_vnni;
    }
#endif
#ifdef DPDF_MODEL2_K256_STRIPE
    if (gru256) {
        q->affine=dpdf_qaffine256_stripe_row_avx2;
        q->pair=NULL;
#ifdef DPDF_HAS_AVX_VNNI
        if (dpdf_has_avx_vnni())
            q->affine=dpdf_qaffine256_stripe_row_vnni;
#endif
#ifdef DPDF_HAS_K256_EVEX
        __builtin_cpu_init();
        if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vnni"))
            q->affine=dpdf_qaffine256_stripe_row_evex;
#endif
    }
#endif
    q->packed_allocation=malloc((size_t)k*n+63);
    if (q->packed_allocation) q->packed=(int8_t *)(((uintptr_t)q->packed_allocation+63)&~(uintptr_t)63);
    q->scale=malloc(n*sizeof(float)); q->sum=calloc(n,sizeof(int32_t));
    if (!q->packed || !q->scale || !q->sum) { dpdf_qdestroy(q); return NULL; }
    return q;
}

#ifdef DPDF_LAB_DENSE_STRIPE_INIT
#include "dense_stripe_init.h"
int dpdf_qtry_create_striped256(const float *weight,dpdf_qmatrix **result)
{
    _Alignas(32) uint32_t maxima[N];
    if (!collect_dense_maxima(weight,maxima))
        return 0;
    dpdf_qmatrix *q=allocate_qmatrix(K,N,1);
    if (q)
        pack_dense_k256_avx2(weight,maxima,q->packed,q->scale,q->sum);
    *result=q;
    return 1;
}
#endif

static dpdf_qmatrix *qcreate(const float *w,int k,int n,int gru256) {
    (void)gru256;
    if (!w || k<=0 || k>512 || k%8 || n<=0 || n%8) return NULL;
    dpdf_qmatrix *q=allocate_qmatrix(k,n,gru256);
    if (!q) return NULL;
#ifdef DPDF_LAB_QPACK_W7_AVX2
    if (!gru256 && pack_w7_avx2(w,k,n,q->packed,32,q->scale,q->sum))
        return q;
#endif
#ifdef DPDF_LAB_WIDE_PAIR
    if (!pack_weights(w, k, n, q->packed, 32, q->scale, q->sum,gru256)) {
        dpdf_qdestroy(q);
        return NULL;
    }
#else
    for (int c=0;c<n;++c) {
        float maximum=0;
        for (int j=0;j<k;++j) { if (!isfinite(w[j*n+c])) { dpdf_qdestroy(q); return NULL; } maximum=fmaxf(maximum,fabsf(w[j*n+c])); }
        float scale=maximum>0 ? maximum/63.0f : 1.0f; q->scale[c]=scale;
        for (int j=0;j<k;++j) {
            int v=(int)nearbyintf(w[j*n+c]/scale);
            if (v>63) v=63;
            if (v< -63) v= -63;
            /* Each vector contains four K entries for each of eight outputs. */
            size_t index=(c/8)*k*8+(j/4)*32;
            if (gru256) index=(c/64)*16384+(j/4)*256+((c/8)%8)*32;
            q->packed[index+(c%8)*4+j%4]=(int8_t)v;
            q->sum[c]+=v;
        }
    }
#endif
    return q;
}
dpdf_qmatrix *dpdf_qcreate(const float *w,int k,int n) {
    return qcreate(w,k,n,0);
}
#ifdef DPDF_MODEL2_K256_STRIPE
dpdf_qmatrix *dpdf_qcreate_gru256(const float *w) {
    return qcreate(w,256,768,1);
}
#endif
size_t dpdf_qbytes(const dpdf_qmatrix *q) {
    return q ? sizeof(*q)+(size_t)q->k*q->n+63+(size_t)q->n*8 : 0;
}

#ifdef DPDF_LAB_WIDE_PAIR
dpdf_qpair192 *dpdf_qpair192_create(const float *forward, const float *reverse) {
    __builtin_cpu_init();
    if (!__builtin_cpu_supports("avx512f") || !__builtin_cpu_supports("avx512vnni"))
        return NULL;
    dpdf_qpair192 *pair = aligned_alloc(_Alignof(dpdf_qpair192), sizeof(*pair));
    if (!pair)
        return NULL;
    if (!pack_weights(forward, 64, 192, pair->weights, 64, pair->scales[0], pair->sums[0],0) ||
        !pack_weights(reverse, 64, 192, pair->weights + 32, 64, pair->scales[1], pair->sums[1],0)) {
        free(pair);
        return NULL;
    }
    pair->transform = dpdf_qpair192_avx2_quant;
#ifdef DPDF_HAS_AVX_VNNI
    if (dpdf_has_avx_vnni())
        pair->transform = dpdf_qpair192_vnni_quant;
#endif
    return pair;
}

size_t dpdf_qpair192_bytes(const dpdf_qpair192 *pair) {
    return pair ? sizeof(*pair) : 0;
}

void dpdf_qpair192_apply(const dpdf_qpair192 *pair, const float *x, const float *forward_bias,
                        const float *reverse_bias, float *forward, float *reverse, int rows) {
    pair->transform(pair, x, forward_bias, reverse_bias, forward, reverse, rows);
}
#endif

/* Select at matrix creation, never inside a dot-product loop. */
int dpdf_has_avx_vnni(void) {
#ifdef DPDF_HAS_AVX_VNNI
    __builtin_cpu_init();
    return !!__builtin_cpu_supports("avxvnni");
#else
    return 0;
#endif
}

void dpdf_qaffine(const dpdf_qmatrix *q,const float *x,const float *bias,float *y,int m) {
    q->affine(q,x,bias,y,m);
}
void dpdf_qaffine_pair(const dpdf_qmatrix *q0,const dpdf_qmatrix *q1,const float *x,
                       const float *b0,const float *b1,float *y0,float *y1,int m) {
    q0->pair(q0,q1,x,b0,b1,y0,y1,m);
}

#define DPDF_QAFFINE_IMPL dpdf_qaffine_avx2
#define DPDF_QPAIR_IMPL dpdf_qaffine_pair_avx2
#include "int8_kernels.inc"

/* Reuse the matrix's existing ISA selection; never probe inside the kernel. */
int dpdf_qaffine_cm64(const dpdf_qmatrix *q,const float *x,const float *bias,float *y,int rows) {
#ifdef DPDF_HAS_AVX_VNNI
    if (q && q->affine==dpdf_qaffine_vnni)
        return dpdf_qaffine_cm64_vnni(q,x,bias,y,rows);
#endif
    return qaffine_cm64_avx2(q,x,bias,y,rows);
}
