#include "libspu2_internal.h"

long SpuSetTransferMode(long mode)
{
    long trans_mode;

    switch (mode) {
    case SPU_TRANSFER_BY_DMA:
        trans_mode = 0;
        break;
    case SPU_TRANSFER_BY_IO:
        trans_mode = 1;
        break;
    default:
        trans_mode = 0;
        break;
    }
    _spu_trans_mode = mode;
    _spu_transMode = trans_mode;
    return trans_mode;
}
