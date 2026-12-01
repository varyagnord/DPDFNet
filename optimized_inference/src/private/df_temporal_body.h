#include <immintrin.h>

enum { BINS = 96, INPUT_CHANNELS = 32, HISTORY_CHANNELS = 64, TAPS = 5, OUTPUT_CHANNELS = 5 };

/* One group of five outputs. The caller supplies the first channel of the
 * group at time zero. Time advances over the whole 64-channel history. */
void DPDF_TEMPORAL_KERNEL(const float *restrict input, const float *restrict weights,
                   const float *restrict bias, float *restrict output) {
    for (int col = 0; col < BINS; col += WIDTH * BLOCKS) {
        vector sums[OUTPUT_CHANNELS][BLOCKS];
#pragma GCC unroll 5
        for (int out = 0; out < OUTPUT_CHANNELS; ++out) {
            const vector initial = broadcast(bias ? bias[out] : 0.0f);
#pragma GCC unroll 3
            for (int lane = 0; lane < BLOCKS; ++lane)
                sums[out][lane] = initial;
        }

        for (int channel = 0; channel < INPUT_CHANNELS; ++channel) {
            for (int tap = 0; tap < TAPS; ++tap) {
                const float *row = input + (tap * HISTORY_CHANNELS + channel) * BINS + col;
                const int weight_index = channel * TAPS + tap;
                vector samples[BLOCKS];
#pragma GCC unroll 3
                for (int lane = 0; lane < BLOCKS; ++lane)
                    samples[lane] = load(row + lane * WIDTH);
#pragma GCC unroll 5
                for (int out = 0; out < OUTPUT_CHANNELS; ++out) {
                    const vector weight = broadcast(weights[out * INPUT_CHANNELS * TAPS + weight_index]);
#pragma GCC unroll 3
                    for (int lane = 0; lane < BLOCKS; ++lane)
                        sums[out][lane] = fma(weight, samples[lane], sums[out][lane]);
                }
            }
        }

#pragma GCC unroll 5
        for (int out = 0; out < OUTPUT_CHANNELS; ++out) {
#pragma GCC unroll 3
            for (int lane = 0; lane < BLOCKS; ++lane)
                store(output + out * BINS + col + lane * WIDTH, sums[out][lane]);
        }
    }
}
