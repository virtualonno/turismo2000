#include "libspu2_internal.h"

void _spu_setInTransfer(long mode)
{
    if (mode == 1) {
        _spu_inTransfer = 0;
    } else {
        _spu_inTransfer = 1;
    }
}

long _spu_getInTransfer(void)
{
    return _spu_inTransfer != 1;
}
