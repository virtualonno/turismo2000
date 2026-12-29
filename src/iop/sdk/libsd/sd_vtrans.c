#include "sd_internal.h"

int sceSdVoiceTrans(short channel, u_short mode, u_char *m_addr,
                    u_int s_addr, u_int size)
{
    int ret = -1;

    sceSdSetAddr((u_short)(SD_A_TSA | channel), s_addr);
    g_sd_trans_addr[channel] = (int)s_addr >> 1;

    if ((mode & SD_TRANS_BY_IO) == 0)
        g_sd_trans_mode[channel] = 0;
    else
        g_sd_trans_mode[channel] = 1;

    if ((mode & 3) == SD_TRANS_MODE_WRITE) {
        g_sd_trans_intr_mode[channel] = channel;
        ret = _sd_voice_write(channel, m_addr, size);
    } else if ((mode & 3) == SD_TRANS_MODE_READ) {
        g_sd_trans_intr_mode[channel] = channel;
        ret = _sd_voice_read(channel, m_addr, size);
    }

    g_sd_trans_status[channel] = 0;
    return ret;
}
