#ifndef _IOP_LIBCDVD_H
#define _IOP_LIBCDVD_H

#include "iop/kernel.h"

#define SCECdINIT 0x00
#define SCECdSpinNom 1
#define SCECdSecS2048 0

#define SCECdFuncRead 1
#define SCECdFuncSeek 4
#define SCECdFuncStandby 5
#define SCECdFuncStop 6
#define SCECdFuncPause 7

typedef struct {
    u_char trycount;
    u_char spindlctrl;
    u_char datapattern;
    u_char pad;
} sceCdRMode;

typedef struct {
    u_int lsn;
    u_int size;
    char name[16];
    u_char date[8];
} sceCdlFILE;

extern int sceCdInit(int init_mode);
extern int sceCdRead(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode);
extern int sceCdDiskReady(int mode);
extern int *sceCdCallback(void (*func)(int));

#endif /* _IOP_LIBCDVD_H */
