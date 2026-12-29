#include "libspu2_internal.h"

unsigned long SpuSetTransferStartAddr(unsigned long addr)
{
    if (addr < 0x5010 || addr > 0x1ffff8) {
        return 0;
    }
    _spu_tsa[1] = addr >> 1;
    return _spu_tsa[1] << 1;
}
