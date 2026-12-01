#include "extended_ops.h"
#include <immintrin.h>

typedef __m256 vector;
#define DPDF_TEMPORAL_KERNEL dpdf_df_temporal_avx2
#define WIDTH 8
#define BLOCKS 2
#define load _mm256_loadu_ps
#define store _mm256_storeu_ps
#define broadcast _mm256_set1_ps
#define fma _mm256_fmadd_ps
#include "df_temporal_body.h"
