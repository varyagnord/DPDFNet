#include "support.h"
#include <xmmintrin.h>
int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "Usage: %s model8/weights.f32\n", argv[0]); return 2; }
    const dpdfnet_model_info *info = dpdfnet_get_model_info(DPDFNET_MODEL_8);
    float *weights = read_weights(argv[1], info);
    dpdfnet_model *m = weights ? dpdfnet_create(DPDFNET_MODEL_8, weights, info->weight_floats) : NULL;
    free(weights);
    float *state = calloc(info->state_floats, sizeof(float));
    if (!m || !state) { free(state); dpdfnet_destroy(m); return 1; }
    const float scales[] = {1.0f, 0.001f, 8.0f, 0.0f};
    const unsigned original_mxcsr = _mm_getcsr();
    int passes = 1;
#ifdef DPDF_TRAIN_AVX512F_GATES
    if (__builtin_cpu_supports("avx512f")) passes = 2;
#endif
    int status = 0;
    float spec[962];
    for (int pass = 0; pass < passes && !status; ++pass) {
        if (pass != 0) {
            // The ordinary runtime preserves AVX2 ordering with any unmasked trap.
            _mm_setcsr(original_mxcsr & ~(_MM_MASK_DIV_ZERO | _MM_EXCEPT_DIV_ZERO));
        }
        for (size_t stream = 0; stream < 4 && !status; ++stream) {
            status = dpdfnet_init_state(DPDFNET_MODEL_8, state);
            for (size_t frame = 0; frame < 1000 && !status; ++frame) {
                synthetic_spectrum(spec, frame, scales[stream]);
                status = dpdfnet_process(m, spec, state, spec, state);
            }
        }
        _mm_setcsr(original_mxcsr);
    }
    dpdfnet_destroy(m);
    free(state);
    if (status) return 1;
    printf("Model-8 profile collected: %d pass(es), %d hops.\n", passes, passes * 4000);
    return 0;
}
