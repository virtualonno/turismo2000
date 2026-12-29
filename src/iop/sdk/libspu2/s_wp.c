#include "libspu2_internal.h"

extern void _spu_Fw(unsigned char *addr, unsigned long size);

unsigned long SpuWritePartly(unsigned char *addr, unsigned long size)
{
    unsigned long tsa;

    if (size > 0x1faff0) {
        size = 0x1faff0;
    }
    tsa = _spu_tsa[1] << 1;
    _spu_Fw(addr, size);
    _spu_tsa[1] = (tsa + size) >> 1;
    if (!_spu_transferCallback) {
        _spu_inTransfer = 0;
    }
    return size;
}
