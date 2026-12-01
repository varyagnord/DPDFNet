#ifndef DPDF_EXTENDED_OPS_H
#define DPDF_EXTENDED_OPS_H
#include "full_ops.h"
typedef struct dpdf_dense dpdf_dense;
typedef struct dpdf_convop dpdf_convop;
/* precision: 0=FP32, 16=FP16 weights/FP32 arithmetic, 8=dynamic W8A8.
 * Dense source is input-major; tiled=64 accepts [N/64,K,64] source packing. */
#ifdef DPDF_MODEL2_K256_STRIPE
dpdf_dense *dpdf_dense_create_gru256(const float *,const float *,int);
#endif
dpdf_dense *dpdf_dense_create(const float *,const float *,int,int,int,int);
void dpdf_dense_destroy(dpdf_dense *);
int dpdf_dense_run_cm64(dpdf_dense *,const float *,float *,int);
void dpdf_dense_run(dpdf_dense *,const float *,float *,int);
size_t dpdf_dense_bytes(const dpdf_dense *);
dpdf_convop *dpdf_convop_create(const float *,const float *,int,int,int,int,int,int,int,int,int,int,int,int,int,int);
void dpdf_convop_destroy(dpdf_convop *);
void dpdf_convop_run(dpdf_convop *,const float *,float *);

#ifdef DPDF_LAB_DF_TEMPORAL
int dpdf_convop_run_temporal(dpdf_convop *, dpdf_convop *, const float *, float *, float *);
void dpdf_df_temporal_avx2(const float *, const float *, const float *, float *);
#ifdef DPDF_LAB_DF_TEMPORAL_WIDE
void dpdf_df_temporal_avx512f(const float *, const float *, const float *, float *);
#endif
#endif

#ifdef DPDF_LAB_SKIP_FUSION
int dpdf_convop_run_skip_relu_add(dpdf_convop *, const float *, const float *, float *);
#endif
size_t dpdf_convop_bytes(const dpdf_convop *);
#endif
