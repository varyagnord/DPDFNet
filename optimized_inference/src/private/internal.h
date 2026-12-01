#ifndef DPDF_INTERNAL_H
#define DPDF_INTERNAL_H
#include "dpdf_dprnn.h"
#include <stdint.h>
typedef void (*dpdf_affine_fn)(const float *, const float *, const float *, float *, int, int, int);
typedef void (*dpdf_gates_fn)(const float *, const float *, const float *, float *, int);
typedef void (*dpdf_norm_fn)(float *,const float *,const float *,const float *,const float *,float,int);
void dpdf_affine_scalar(const float *, const float *, const float *, float *, int, int, int);
void dpdf_gates_scalar(const float *, const float *, const float *, float *, int);
#ifdef DPDF_X86_DISPATCH
void dpdf_transpose_avx2(const float *,float *,int,int);
typedef struct dpdf_qmatrix dpdf_qmatrix;
dpdf_qmatrix *dpdf_qcreate(const float *, int, int);
#ifdef DPDF_LAB_DENSE_TILED256
/* Zero asks the caller to use the legacy path. One supplies the result, or NULL on allocation failure. */
int dpdf_qtry_create_tiled64_256x768(const float *,dpdf_qmatrix **);
#endif
void dpdf_qdestroy(dpdf_qmatrix *);
size_t dpdf_qbytes(const dpdf_qmatrix *);

#ifdef DPDF_LAB_WIDE_PAIR
typedef struct dpdf_qpair192 dpdf_qpair192;
dpdf_qpair192 *dpdf_qpair192_create(const float *, const float *);
size_t dpdf_qpair192_bytes(const dpdf_qpair192 *);
void dpdf_qpair192_apply(const dpdf_qpair192 *, const float *, const float *, const float *,
                        float *, float *, int);
#endif
int dpdf_qaffine_cm64(const dpdf_qmatrix *,const float *,const float *,float *,int);
void dpdf_qaffine(const dpdf_qmatrix *, const float *, const float *, float *, int);
void dpdf_qaffine_pair(const dpdf_qmatrix *, const dpdf_qmatrix *, const float *,
                       const float *, const float *, float *, float *, int);
void dpdf_pack_fp16(const float *, uint16_t *, size_t);
void dpdf_affine_fp16(const float *, const uint16_t *, const float *, float *, int, int, int);
void dpdf_affine_avx2(const float *, const float *, const float *, float *, int, int, int);
void dpdf_gates_avx2(const float *, const float *, const float *, float *, int);
#ifdef DPDF_HAS_AVX512F_GATES
void dpdf_gates_avx512f(const float *, const float *, const float *, float *, int);
#endif
void dpdf_activations_avx2(const float *, float *, float *, size_t);
void dpdf_norm_residual_avx2(float *,const float *,const float *,const float *,const float *,float,int);
#endif
#endif
