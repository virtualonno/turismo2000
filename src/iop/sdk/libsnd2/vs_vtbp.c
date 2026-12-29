#include "libsnd2_internal.h"

extern void _spu_setInTransfer(long mode);

short SsVabTransBodyPartly(unsigned char *addr, unsigned long bufsize, short vabid)
{
    static short vabid_old = -1;
    unsigned long size;

    if (vabid < 0 || vabid > 16) {
        _spu_setInTransfer(0);
        return -1;
    }

    if (_svm_vab_used[vabid] != 2) {
        _spu_setInTransfer(0);
        return -1;
    }

    if (_svm_vab_not_send_size == 0) {
        vabid_old = vabid;
        _svm_vab_not_send_size = _svm_vab_total[vabid];
        SpuSetTransferMode(SPU_TRANSFER_BY_DMA);
        if (SpuSetTransferStartAddr(_svm_vab_start[vabid]) == 0) {
            _svm_vab_not_send_size = 0;
            vabid_old = -1;
            _spu_setInTransfer(0);
            return -1;
        }
    }

    if (vabid_old != vabid) {
        _spu_setInTransfer(0);
        return -1;
    }

    size = bufsize;
    if ((unsigned long)_svm_vab_not_send_size < size) {
        size = _svm_vab_not_send_size;
    }
    _spu_setInTransfer(1);
    SpuWritePartly(addr, size);
    _svm_vab_not_send_size -= size;
    if (_svm_vab_not_send_size != 0) {
        return -2;
    }

    vabid_old = -1;
    _svm_vab_not_send_size = 0;
    _svm_vab_used[vabid] = 1;
    return vabid;
}
