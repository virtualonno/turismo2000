#include "libspu2_internal.h"

void _SpuCallback(SpuIRQCallbackProc func)
{
    _spu_irq_callback = func;
}
