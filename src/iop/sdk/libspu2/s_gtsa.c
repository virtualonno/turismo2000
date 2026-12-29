#include "libspu2_internal.h"

unsigned long SpuGetTransferStartAddr(void)
{
    return _spu_tsa[1] << 1;
}
