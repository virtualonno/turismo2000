#include "iop/libspu2.h"

extern long _spu_trans_mode;
extern long _spu_inTransfer;
extern volatile unsigned short gDMADeliverEvent;

long SpuIsTransferCompleted(long flag)
{
    long ev;

    if (_spu_trans_mode == SPU_TRANSFER_BY_IO) {
        return 1;
    }
    if (_spu_inTransfer == 1) {
        return 1;
    }

    ev = (short)gDMADeliverEvent;
    if (flag == SPU_TRANSFER_WAIT) {
        if (!ev) {
            while (!gDMADeliverEvent) {
            }
            gDMADeliverEvent = 0;
        }
        _spu_inTransfer = 1;
        return 1;
    }

    if (ev == 1) {
        _spu_inTransfer = 1;
        gDMADeliverEvent = 0;
    }
    return ev;
}
