#include "sd_internal.h"

static u_char g_sd_zero_buf[0x400] = { 0 };

int sceSdClearEffectWorkArea(int core, int channel, int effect_mode)
{
    u_int size;
    u_int start_addr;
    int loop;
    int saved_mode = 0;
    int old_mode;
    volatile sceSdTransCallback old_cb = NULL;

    if ((u_int)effect_mode >= SD_REV_MODE_MAX)
        return -1;

    if (effect_mode == SD_REV_MODE_OFF)
        size = 0x20;
    else
        size = g_sd_rev_workareasize[effect_mode] << 3;

    {
        u_int eea = _sd_get_eea(core);
        u_int span = size - 2;
        start_addr = (eea - span) >> 1;
    }

    start_addr -= 0x20;
    size += 0x40;

    old_mode = g_sd_trans_mode[channel];
    if (old_mode == 1) {
        g_sd_trans_mode[channel] = 0;
        saved_mode = 1;
    }
    loop = 1;
    if (g_sd_trans_cb[channel] != NULL) {
        old_cb = g_sd_trans_cb[channel];
        g_sd_trans_cb[channel] = NULL;
    }

    do {
        u_int chunk = 0x400;

        if (size <= 0x400) {
            chunk = size;
            loop = 0;
        }
        sceSdVoiceTrans((short)channel, SD_TRANS_MODE_WRITE, g_sd_zero_buf,
                        start_addr << 1, chunk);
        sceSdVoiceTransStatus((short)channel, SD_TRANS_STATUS_WAIT);
        size -= 0x400;
        start_addr += 0x200;
    } while (loop);

    if (saved_mode)
        g_sd_trans_mode[channel] = old_mode;
    if (old_cb != NULL)
        g_sd_trans_cb[channel] = old_cb;

    return 0;
}
