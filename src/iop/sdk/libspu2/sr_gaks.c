#include "libspu2_internal.h"

long SpuRGetAllKeysStatus(long min_, long max_, char *status)
{
    long v;

    if (min_ < 0) {
        min_ = 0;
    }
    if (min_ >= 24) {
        goto invalid;
    }
    if (max_ >= 24) {
        max_ = 23;
    }
    if (max_ < 0) {
invalid:
        return SPU_INVALID_ARGS;
    }
    if (max_ < min_) {
        return SPU_INVALID_ARGS;
    }

    max_++;
    for (v = min_; v < max_; v++) {
        unsigned short envx;
        long key;

        envx = _spu_RXX[(v << 3) + (_spu_core << 9) + 5];
        key = _spu_keystat[_spu_core] & (1 << v);
        if (key) {
            if (envx) {
                status[v] = SPU_ON;
            } else {
                status[v] = SPU_ON_ENV_OFF;
            }
        } else {
            if (envx) {
                status[v] = SPU_OFF_ENV_ON;
            } else {
                status[v] = SPU_OFF;
            }
        }
    }

    return SPU_SUCCESS;
}

void SpuGetAllKeysStatus(char *status)
{
    SpuRGetAllKeysStatus(0, 23, status);
}
