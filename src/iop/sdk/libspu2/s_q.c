#include "iop/kernel.h"
#include "iop/libspu2.h"

extern long _spu_isCalled;
extern volatile SpuTransferCallbackProc _spu_transferCallback;
extern volatile SpuIRQCallbackProc _spu_IRQCallback;
extern void _SpuDataCallback(void (*func)(void));
extern void _SpuAutoDMACallback(void (*func)(void));

void SpuQuit(void)
{
    int oldstat;

    if (_spu_isCalled == 1) {
        _spu_isCalled = 0;
        CpuDisableIntr();
        _spu_transferCallback = NULL;
        _spu_IRQCallback = NULL;
        _SpuDataCallback(NULL);
        _SpuAutoDMACallback(NULL);
        ReleaseIntrHandler(INUM_DMA_7);
        ReleaseIntrHandler(INUM_DMA_4);
        ReleaseIntrHandler(INUM_SPU);
        DisableIntr(INUM_DMA_7, &oldstat);
        DisableIntr(INUM_DMA_4, &oldstat);
        DisableIntr(INUM_SPU, &oldstat);
        CpuEnableIntr();
    }
}
