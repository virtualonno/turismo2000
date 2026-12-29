#include "libspu2_internal.h"

void _SpuDataCallback(void (*func)(void))
{
    int dummy;

    ReleaseIntrHandler(INUM_DMA_7);
    RegisterIntrHandler(INUM_DMA_7, HTYPE_C, (intr_handler)func, &dummy);
}

void _SpuAutoDMACallback(void (*func)(void))
{
    int dummy;

    ReleaseIntrHandler(INUM_DMA_4);
    RegisterIntrHandler(INUM_DMA_4, HTYPE_C, (intr_handler)func, &dummy);
}
