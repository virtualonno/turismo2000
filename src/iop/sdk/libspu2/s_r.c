#include "libspu2_internal.h"

extern void _spu_Fr(unsigned char *addr, unsigned long size);

unsigned long SpuRead(unsigned char *addr, unsigned long size)
{
    if (size > 0x1faff0) {
        size = 0x1faff0;
    }
    _spu_Fr(addr, size);
    if (_spu_transferCallback == NULL) {
        _spu_inTransfer = 0;
    }
    return size;
}
