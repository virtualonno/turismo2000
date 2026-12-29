#include "iop/types.h"

typedef void (*SpuTransferCallbackProc)(void);

extern long _spu_inTransfer;
extern SpuTransferCallbackProc _spu_transferCallback;
extern void _spu_Fw(unsigned char *addr, unsigned long size);
extern void _spu_FwAutoDMA(unsigned char *addr, unsigned long size, unsigned long mode);
extern long _spu_StopAutoDMA(void);
extern long _spu_AutoDMAGetStatus(void);

unsigned long SpuWrite(unsigned char *addr, unsigned long size)
{
    if (size > 0x1faff0) {
        size = 0x1faff0;
    }
    _spu_Fw(addr, size);
    if (_spu_transferCallback == NULL) {
        _spu_inTransfer = 0;
    }
    return size;
}

unsigned long SpuAutoDMAWrite(unsigned char *addr, unsigned long size, unsigned long mode)
{
    if (mode == 1) {
        size >>= mode;
    }
    _spu_FwAutoDMA(addr, size, mode);
    return size;
}

long SpuAutoDMAStop(void)
{
    return _spu_StopAutoDMA();
}

long SpuAutoDMAGetStatus(void)
{
    return _spu_AutoDMAGetStatus();
}
