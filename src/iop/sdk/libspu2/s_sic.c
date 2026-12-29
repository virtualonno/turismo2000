#include "libspu2_internal.h"

SpuIRQCallbackProc SpuSetIRQCallback(SpuIRQCallbackProc func)
{
    SpuIRQCallbackProc prev = _spu_IRQCallback;

    if (func != prev) {
        _spu_IRQCallback = func;
        _SpuCallback(func);
    }

    return prev;
}
