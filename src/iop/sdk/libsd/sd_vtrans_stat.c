#include "sd_internal.h"

u_int sceSdVoiceTransStatus(short channel, short flag)
{
    if (g_sd_trans_mode[channel] == 1)
        return 1;
    if (g_sd_trans_status[channel] == 1)
        return 1;

    if (flag == SD_TRANS_STATUS_WAIT) {
        while (g_sd_dma_finish[channel] == 0)
            ;
        g_sd_trans_status[channel] = 1;
        g_sd_dma_finish[channel] = 0;
        return 1;
    } else {
        if (g_sd_dma_finish[channel] != 0) {
            g_sd_trans_status[channel] = 1;
            g_sd_dma_finish[channel] = 0;
        }
        return (short)g_sd_dma_finish[channel];
    }
}
