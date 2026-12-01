#ifndef DPDF_TEMPORAL_WEIGHTS_H
#define DPDF_TEMPORAL_WEIGHTS_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static inline int dpdf_temporal_finite(const float *data, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        uint32_t bits;
        memcpy(&bits, data + i, sizeof bits);
        if ((bits & UINT32_C(0x7f800000)) == UINT32_C(0x7f800000))
            return 0;
    }
    return 1;
}
#endif
