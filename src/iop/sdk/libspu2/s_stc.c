#include "libspu2_internal.h"

SpuTransferCallbackProc SpuSetTransferCallback(SpuTransferCallbackProc func)
{
    SpuTransferCallbackProc prev = _spu_transferCallback;

    if (func != prev) {
        _spu_transferCallback = func;
    }
    return prev;
}

SpuTransferCallbackProc SpuAutoDMASetCallback(SpuTransferCallbackProc func)
{
    SpuTransferCallbackProc prev = _spu_AutoDMACallback;

    if (func != prev) {
        _spu_AutoDMACallback = func;
    }
    return prev;
}
