#include "extended_ops.h"
#include <immintrin.h>

typedef __m512 vector;
#define DPDF_TEMPORAL_KERNEL dpdf_df_temporal_avx512f
#define WIDTH 16
#define BLOCKS 3
#define load _mm512_loadu_ps
#define store _mm512_storeu_ps
#define broadcast _mm512_set1_ps
#define fma _mm512_fmadd_ps
#include "df_temporal_body.h"
