#include "libspu2_internal.h"

long SpuReserveReverbWorkArea(long on_off)
{
    if (on_off == SPU_OFF) {
        _spu_rev_reserve_wa = SPU_OFF;
        return SPU_OFF;
    } else {
        _spu_rev_reserve_wa = SPU_ON;
        return SPU_ON;
    }
}
