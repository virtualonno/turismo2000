#ifndef _IOP_LIBSD_H
#define _IOP_LIBSD_H

#include "iop/kernel.h"

#define SD_P_MVOLL ((0x09 << 8) + (0x01 << 7))
#define SD_P_MVOLR ((0x0a << 8) + (0x01 << 7))
#define SD_P_BVOLL ((0x0f << 8) + (0x01 << 7))
#define SD_P_BVOLR ((0x10 << 8) + (0x01 << 7))

#define SD_TRANS_MODE_WRITE 0
#define SD_BLOCK_MEM_DRY 0
#define SD_BLOCK_LOOP (1 << 4)

#define SD_TRANS_CBProc void *

extern int sceSdInit(int flag);
extern void sceSdSetParam(u_short entry, u_short value);
extern int sceSdBlockTrans(short channel, u_short mode, u_char *m_addr, u_int size, ...);
extern void *sceSdSetTransCallback(u_short channel, SD_TRANS_CBProc func);

#endif /* _IOP_LIBSD_H */
