#include "iop/kernel.h"
#include "iop/libspu2.h"

extern unsigned long _spu_tsa[2];
extern long _spu_transMode;
extern volatile SpuTransferCallbackProc _spu_transferCallback;
extern volatile unsigned short gDMADeliverEvent;
extern unsigned char _spu_zerobuf[1024];
extern long _spu_t(long mode, ...);

unsigned long SpuWrite0(unsigned long size)
{
    volatile SpuTransferCallbackProc saved_cb;
    long saved_trans;
    long trans_changed;
    long cont;
    unsigned long tsa;
    unsigned long total;
    unsigned long chunk;

    saved_cb = NULL;
    saved_trans = _spu_transMode;
    trans_changed = 0;
    if (saved_trans == SPU_TRANSFER_BY_IO) {
        _spu_transMode = SPU_TRANSFER_BY_DMA;
        trans_changed = 1;
    }

    cont = 1;
    tsa = _spu_tsa[1];
    if (_spu_transferCallback != NULL) {
        saved_cb = _spu_transferCallback;
        _spu_transferCallback = NULL;
    }

    total = 0;
    do {
        if (size > 1024) {
            chunk = 1024;
        } else {
            chunk = (size >> 6) << 6;
            if (chunk < size) {
                chunk += 64;
            }
            cont = 0;
        }
        _spu_t(2, tsa);
        _spu_t(1);
        FlushDcache();
        _spu_t(3, _spu_zerobuf, chunk);
        while (!gDMADeliverEvent) {
        }
        gDMADeliverEvent = 0;
        size -= 1024;
        tsa += 512;
        total += chunk;
    } while (cont);

    if (trans_changed) {
        _spu_transMode = saved_trans;
    }
    if (saved_cb != NULL) {
        _spu_transferCallback = saved_cb;
    }

    return total;
}
