#include "libspu2_internal.h"

long SpuSetMute(long on_off)
{
    switch (on_off) {
    case SPU_OFF:
        _spu_RXX[(_spu_core << 9) + 0xcd] |= 0x4000;
        break;
    case SPU_ON:
        _spu_RXX[(_spu_core << 9) + 0xcd] &= ~0x4000;
        break;
    default:
        break;
    }

    return on_off;
}
