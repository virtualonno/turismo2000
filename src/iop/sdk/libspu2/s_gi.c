#include "libspu2_internal.h"

long SpuGetIRQ(void)
{
    if (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x40) {
        return SPU_ON;
    } else {
        return SPU_OFF;
    }
}
