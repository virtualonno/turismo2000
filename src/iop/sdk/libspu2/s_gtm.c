#include "libspu2_internal.h"

long SpuGetTransferMode(void)
{
    switch (_spu_transMode) {
    case 0:
        _spu_trans_mode = SPU_TRANSFER_BY_DMA;
        break;
    case 1:
        _spu_trans_mode = SPU_TRANSFER_BY_IO;
        break;
    default:
        _spu_trans_mode = SPU_TRANSFER_BY_DMA;
        break;
    }
    return _spu_trans_mode;
}
