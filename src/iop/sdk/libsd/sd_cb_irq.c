#include "sd_internal.h"

sceSdIRQCallback sceSdSetIRQCallback(sceSdIRQCallback func)
{
    sceSdIRQCallback old = g_sd_irq_cb;

    if (func != old) {
        g_sd_irq_cb = func;
        g_sd_spu2_intr = func;
    }
    return old;
}
