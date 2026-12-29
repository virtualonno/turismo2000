#include "libspu2_internal.h"

long SpuGetMute(void)
{
    if (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x4000) {
        return SPU_OFF;
    } else {
        return SPU_ON;
    }
}
