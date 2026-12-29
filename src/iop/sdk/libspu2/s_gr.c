#include "libspu2_internal.h"

long SpuGetReverb(void)
{
    if (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x80) {
        return SPU_ON;
    } else {
        return SPU_OFF;
    }
}
