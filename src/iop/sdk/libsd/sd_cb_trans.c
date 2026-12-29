#include "sd_internal.h"

sceSdTransCallback sceSdSetTransCallback(u_short channel,
                                         sceSdTransCallback func)
{
    sceSdTransCallback old = g_sd_trans_cb[channel];

    if (func != old)
        g_sd_trans_cb[channel] = func;
    return old;
}
