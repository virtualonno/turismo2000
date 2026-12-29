#include "libspu2_internal.h"

long SpuSetNoiseClock(long n_clock)
{
    long clock;

    if (n_clock < 0) {
        clock = 0;
    } else if (n_clock > 0x3f) {
        clock = 0x3f;
    } else {
        clock = n_clock;
    }

    _spu_RXX[(_spu_core << 9) + 0xcd] =
        (_spu_RXX[(_spu_core << 9) + 0xcd] & 0xc0ff) | ((clock & 0x3f) << 8);

    return clock;
}
