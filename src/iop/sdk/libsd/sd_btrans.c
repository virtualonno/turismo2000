#include "sd_internal.h"

int sceSdBlockTrans(short channel, u_short mode, u_char *m_addr, u_int size)
{
    int dir = mode & 3;

    switch (dir) {
    case SD_TRANS_MODE_WRITE:
        g_sd_trans_intr_mode[channel] = channel + 0x100;
        if (mode & SD_BLOCK_LOOP) {
            g_sd_trans_intr_mode[channel] = channel + 0x1100;
            size >>= 1;
        }
        _sd_block_write(m_addr, size, channel, mode);
        return size;

    case SD_TRANS_MODE_READ:
        g_sd_trans_intr_mode[channel] = channel + 0x100;
        if (mode & SD_BLOCK_LOOP) {
            g_sd_trans_intr_mode[channel] = channel + 0x1100;
            size >>= 1;
        }
        _sd_block_read(m_addr, size, channel, mode);
        return size;

    case SD_TRANS_MODE_STOP:
        return _sd_block_stop(channel);

    default:
        return -1;
    }
}

u_int sceSdBlockTransStatus(short channel, short flag)
{
    (void)flag;
    return _sd_block_stat(channel);
}
