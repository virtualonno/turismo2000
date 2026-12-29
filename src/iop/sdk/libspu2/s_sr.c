#include "libspu2_internal.h"

long SpuSetReverb(long on_off)
{
    switch (on_off) {
    case SPU_OFF:
        _spu_rev_flag = SPU_OFF;
        _spu_RXX[(_spu_core << 9) + 0xcd] &= ~0x80;
        break;
    case SPU_ON:
        _spu_rev_flag = SPU_ON;
        _spu_RXX[(_spu_core << 9) + 0xcd] |= 0x80;
        break;
    default:
        break;
    }

    return _spu_rev_flag;
}
