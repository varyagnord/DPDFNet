#include "w7_panel_avx2.h"

/* Bound the stack independently of caller-provided dimensions. */
enum { W7_MAX_ROWS = 512, W7_MAX_COLS = 192, W7_N8_BYTES = 32 };

static int pack_w7_avx2(const float *source, int k, int n, int8_t *packed,
                 size_t packed_step, float *scales, int32_t *sums)
{
    if (k <= 0 || k > W7_MAX_ROWS || k % 8 || n <= 0 || n > W7_MAX_COLS ||
        n % W7_PANEL_LANES || (packed_step != W7_N8_BYTES && packed_step != 2 * W7_N8_BYTES) ||
        !w7_masked_fp())
        return 0;
    _Alignas(32) uint32_t maxima[W7_MAX_COLS];
    for (int col = 0; col < n; col += W7_PANEL_LANES) {
        if (!w7_scan_panel(source + col, n, k, maxima + col))
            return 0;
    }
    const size_t panel_step = (size_t)(k / 4) * packed_step;
    for (int col = 0; col < n; col += W7_PANEL_LANES) {
        const size_t out = (size_t)(col / W7_PANEL_LANES) * panel_step;
        w7_pack_panel(source + col, n, k, maxima + col, packed + out,
                      packed_step, scales + col, sums + col);
    }
    return 1;
}
