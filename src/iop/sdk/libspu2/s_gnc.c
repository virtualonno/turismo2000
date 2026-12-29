#include "libspu2_internal.h"

long SpuGetNoiseClock(void)
{
    return (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x3f00) >> 8;
}
