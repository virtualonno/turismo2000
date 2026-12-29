#include "libspu2_internal.h"

long SpuIsReverbWorkAreaReserved(long on_off)
{
    if (on_off == SPU_CHECK) {
        return _spu_rev_reserve_wa;
    } else {
        return !_SpuIsInAllocateArea_(_spu_rev_offsetaddr);
    }
}
