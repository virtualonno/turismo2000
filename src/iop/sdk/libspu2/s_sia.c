#include "libspu2_internal.h"

unsigned long SpuSetIRQAddr(unsigned long addr)
{
    if (addr > 0x1ffff8) {
        return 0;
    }
    _spu_FsetRXX(206, addr, 1);
    return addr << 1;
}
