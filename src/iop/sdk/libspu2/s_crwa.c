#include "iop/kernel.h"
#include "iop/libspu2.h"

extern unsigned long _spu_rev_workareasize[SPU_REV_MODE_MAX];
extern long _spu_transMode;
extern volatile SpuTransferCallbackProc _spu_transferCallback;
extern volatile unsigned short gDMADeliverEvent;
extern unsigned char _spu_zerobuf[1024];
extern long _spu_t(long mode, ...);

long SpuClearReverbWorkArea(long mode)
{
    volatile SpuTransferCallbackProc saved_cb;
    long saved_trans;
    long trans_changed;
    long cont;
    unsigned long addr;
    unsigned long size;
    unsigned long chunk;

    saved_cb = NULL;
    trans_changed = 0;

    if (mode < 0 || mode >= SPU_REV_MODE_MAX) {
        return -1;
    }

    if (mode == SPU_REV_MODE_OFF) {
        size = 32;
        addr = 0x1fffe0;
    } else {
        size = _spu_rev_workareasize[mode] << 3;
        addr = (SpuGetReverbEndAddr() - size) >> 1;
    }

    printf("### addr = %d  size = %d\n", (int)addr, (int)size);

    saved_trans = _spu_transMode;
    if (saved_trans == SPU_TRANSFER_BY_IO) {
        _spu_transMode = SPU_TRANSFER_BY_DMA;
        trans_changed = 1;
    }

    cont = 1;
    if (_spu_transferCallback != NULL) {
        saved_cb = _spu_transferCallback;
        _spu_transferCallback = NULL;
    }

    do {
        if (size > 1024) {
            chunk = 1024;
        } else {
            chunk = size;
            cont = 0;
        }
        gDMADeliverEvent = 0;
        _spu_t(2, addr);
        _spu_t(1);
        _spu_t(3, _spu_zerobuf, chunk);
        while (!gDMADeliverEvent) {
        }
        gDMADeliverEvent = 0;
        size -= 1024;
        addr += 512;
    } while (cont);

    if (trans_changed) {
        _spu_transMode = saved_trans;
    }
    if (saved_cb != NULL) {
        _spu_transferCallback = saved_cb;
    }

    return 0;
}
