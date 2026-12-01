#include <immintrin.h>

#define AVX512F __attribute__((target("avx512f")))

static AVX512F inline __m512 exp16(__m512 x)
{
    const __m512 nf = _mm512_roundscale_ps(
        _mm512_mul_ps(x, _mm512_set1_ps(1.4426950408889634f)),
        _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    __m512 r = _mm512_fnmadd_ps(nf, _mm512_set1_ps(0.693145751953125f), x);
    r = _mm512_fnmadd_ps(nf, _mm512_set1_ps(1.428606765330187e-6f), r);
    __m512 p = _mm512_set1_ps(0x1.123d820000000p-7f);
    p = _mm512_fmadd_ps(p, r, _mm512_set1_ps(0x1.5763620000000p-5f));
    p = _mm512_fmadd_ps(p, r, _mm512_set1_ps(0x1.55547c0000000p-3f));
    p = _mm512_fmadd_ps(p, r, _mm512_set1_ps(0x1.fffd0a0000000p-2f));
    p = _mm512_fmadd_ps(p, r, _mm512_set1_ps(0x1.0000000000000p+0f));
    p = _mm512_fmadd_ps(p, r, _mm512_set1_ps(0x1.0000020000000p+0f));
#if DPDF_MODEL_SIZE == 2
    /* The clamp keeps finite exponents integral and in [-126, 126].
     * VSCALEFPS applies the same power of two without an integer round trip. */
    return _mm512_scalef_ps(p, nf);
#else
    const __m512i e = _mm512_slli_epi32(
        _mm512_add_epi32(_mm512_cvttps_epi32(nf), _mm512_set1_epi32(127)), 23);
    return _mm512_mul_ps(p, _mm512_castsi512_ps(e));
#endif
}

static AVX512F inline __m512 sigmoid16(__m512 x)
{
    const __m512 one = _mm512_set1_ps(1.0f);
    __m512 negative = _mm512_sub_ps(_mm512_setzero_ps(), x);
    negative = _mm512_min_ps(_mm512_set1_ps(87.0f), negative);
    negative = _mm512_max_ps(_mm512_set1_ps(-87.0f), negative);
    return _mm512_div_ps(one, _mm512_add_ps(one, exp16(negative)));
}

static AVX512F inline __m512 tanh16(__m512 x)
{
    const __m512 one = _mm512_set1_ps(1.0f);
    const __m512i sign_mask = _mm512_set1_epi32((int)0x80000000u);
    const __m512i bits = _mm512_castps_si512(x);
    const __m512i sign = _mm512_and_si512(bits, sign_mask);
    const __m512 absolute = _mm512_castsi512_ps(_mm512_andnot_si512(sign_mask, bits));
    const __m512 exponent = _mm512_max_ps(_mm512_set1_ps(-87.0f),
                                        _mm512_mul_ps(_mm512_set1_ps(-2.0f), absolute));
    const __m512 e = exp16(exponent);
    const __m512 magnitude = _mm512_div_ps(_mm512_sub_ps(one, e), _mm512_add_ps(one, e));
    return _mm512_castsi512_ps(_mm512_xor_si512(sign, _mm512_castps_si512(magnitude)));
}

static AVX512F inline __m512 gate_sum(const float *a, const float *b)
{
    __m512 left = _mm512_loadu_ps(a);
    __m512 right = _mm512_loadu_ps(b);
    __m512 sum;
    /* The AVX2 baseline takes its first payload from the input projection. */
    __asm__("vaddps {%[right],%[left],%[sum]|%[sum],%[left],%[right]}"
            : [sum] "=v" (sum) : [left] "v" (left), [right] "vm" (right));
    return sum;
}

AVX512F void dpdf_gates_avx512f(const float *a, const float *b, const float *old,
                               float *out, int rows)
{
    for (int row = 0; row < rows; ++row) {
        float reset[64], update[64];
        for (int col = 0; col < 64; col += 16) {
            _mm512_storeu_ps(reset + col, sigmoid16(gate_sum(a + col, b + col)));
            _mm512_storeu_ps(update + col, sigmoid16(gate_sum(a + 64 + col, b + 64 + col)));
        }
        for (int col = 0; col < 64; col += 16) {
            __m512 reset_value = _mm512_loadu_ps(reset + col);
            __m512 bias = _mm512_loadu_ps(a + 128 + col);
            __m512 recurrent = _mm512_loadu_ps(b + 128 + col);
            __asm__("vfmadd132ps {%[recurrent],%[bias],%[reset]|%[reset],%[bias],%[recurrent]}"
                    : [reset] "+v" (reset_value)
                    : [recurrent] "vm" (recurrent), [bias] "v" (bias));
            const __m512 candidate = tanh16(reset_value);
            __m512 delta = _mm512_sub_ps(_mm512_loadu_ps(old + col), candidate);
            __m512 weight = _mm512_loadu_ps(update + col);
            /* Preserve the AVX2 reference's NaN payload selection. */
            __asm__("vfmadd132ps {%[weight],%[candidate],%[delta]|%[delta],%[candidate],%[weight]}"
                    : [delta] "+v" (delta)
                    : [weight] "vm" (weight), [candidate] "v" (candidate));
            _mm512_storeu_ps(out + col, delta);
        }
        a += 192;
        b += 192;
        old += 64;
        out += 64;
    }
}
