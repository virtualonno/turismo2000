#include "libsnd2_internal.h"

extern void _spu_setInTransfer(long mode);

short SsVabTransBody(unsigned char *addr, short vabid)
{
    unsigned long start;

    if (vabid < 0 || vabid > 16) {
        _spu_setInTransfer(0);
        return -1;
    }
    if (_svm_vab_used[vabid] != 2) {
        _spu_setInTransfer(0);
        return -1;
    }

    start = _svm_vab_start[vabid];
    SpuSetTransferMode(SPU_TRANSFER_BY_DMA);
    if (SpuSetTransferStartAddr(start) == 0) {
        _spu_setInTransfer(0);
        return -1;
    }

    SpuWrite(addr, _svm_vab_total[vabid]);
    _svm_vab_used[vabid] = 1;
    return vabid;
}
