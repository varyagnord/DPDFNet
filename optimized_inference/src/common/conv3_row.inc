#include <immintrin.h>
#include <stddef.h>

#if LANES == 16
typedef __m512 row_vector;
typedef __m512_u row_vector_u;
#define splat _mm512_set1_ps
#define store _mm512_storeu_ps
#else
typedef __m256 row_vector;
typedef __m256_u row_vector_u;
#define splat _mm256_set1_ps
#define store _mm256_storeu_ps
#endif

// The frozen VEX interior uses the coefficient as src1, the input
// as src2, and the old accumulator as destination in this encoding.
static inline row_vector ordered_fma(row_vector sum, row_vector weight, const float *input) {
    __asm__("vfmadd231ps %2, %1, %0" : "+v"(sum) : "v"(weight), "m"(*(const row_vector_u *)input));
    return sum;
}

static inline row_vector update(row_vector sum, const float *input,
                                row_vector left, row_vector middle, row_vector right) {
    sum = ordered_fma(sum, left, input - 1);
    sum = ordered_fma(sum, middle, input);
    return ordered_fma(sum, right, input + 1);
}

static void depthwise(float *out, const float *input, const float *weights, float bias, int width) {
    row_vector left = splat(weights[0]);
    row_vector middle = splat(weights[1]);
    row_vector right = splat(weights[2]);
    for (int column = 8; column < width - 8; column += LANES)
        store(out + column, update(splat(bias), input + column, left, middle, right));
}

static void dense(float *out, const float *input, const float *weights, float bias,
                  int rows, int width) {
    int column = 8;
    for (; column + 64 <= width - 8; column += 64) {
        row_vector sum[64 / LANES];
        #pragma GCC unroll 8
        for (int tile = 0; tile < 64 / LANES; ++tile)
            sum[tile] = splat(bias);

        for (int row = 0; row < rows; ++row) {
            const float *x = input + row * width + column;
            const float *w = weights + row * 3;
            row_vector left = splat(w[0]);
            row_vector middle = splat(w[1]);
            row_vector right = splat(w[2]);
            #pragma GCC unroll 8
            for (int tile = 0; tile < 64 / LANES; ++tile)
                sum[tile] = update(sum[tile], x + tile * LANES, left, middle, right);
        }

        #pragma GCC unroll 8
        for (int tile = 0; tile < 64 / LANES; ++tile)
            store(out + column + tile * LANES, sum[tile]);
    }
    for (; column < width - 8; column += LANES) {
        row_vector sum = splat(bias);
        for (int row = 0; row < rows; ++row) {
            const float *w = weights + row * 3;
            sum = update(sum, input + row * width + column,
                         splat(w[0]), splat(w[1]), splat(w[2]));
        }
        store(out + column, sum);
    }
}

void dpdf_conv3_edges(float *, const float *, const float *, float, int, int);

int DPDF_CONV3(const float *x, const float *w, const float *bias, float *y,
          int ci, int hi, int wi, int co, int ho, int wo, int kh, int kw,
          int sh, int sw, int ph, int pw, int group) {
    if (ho != 1 || hi != kh || kh <= 0 || kw != 3 || sh != 1 || sw != 1 || ph != 0 ||
        pw != 1 || wi != wo || wo < 80 || wo % 16 || ci <= 0 || co <= 0 || group <= 0 ||
        ci % group || co % group || (_mm_getcsr() & _MM_MASK_MASK) != _MM_MASK_MASK)
        return 0;

    const int rows = ci / group * kh;
    const int channels = co / group;
    for (int output = 0; output < co; ++output) {
        const float *input = x + (output / channels) * rows * wi;
        const float *weights = w + output * rows * 3;
        float *out = y + output * wo;
        float initial = bias ? bias[output] : 0.0f;
        if (rows == 1)
            depthwise(out, input, weights, initial, wo);
        else
            dense(out, input, weights, initial, rows, wo);
        dpdf_conv3_edges(out, input, weights, initial, rows, wo);
    }
    return 1;
}
