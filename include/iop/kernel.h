#ifndef _IOP_KERNEL_H
#define _IOP_KERNEL_H

#ifndef NULL
#define NULL ((void *)0)
#endif

typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;

#define RESIDENT_END 0
#define NO_RESIDENT_END 1

#define TH_C 0x02000000

struct ThreadParam {
    u_int attr;
    u_int option;
    void *entry;
    int stackSize;
    int initPriority;
};

enum INUM {
    INUM_SPU = 9,
    INUM_DMA_4 = 36,
    INUM_DMA_7 = 40
};

struct BootMode {
    int id;
    int flags;
};

extern void FlushDcache(void);
extern struct BootMode *QueryBootMode(int mode);

extern int CpuEnableIntr(void);
extern int EnableIntr(int intrcode);

extern void *AllocSysMemory(int type, unsigned long size, void *addr);

extern int CreateThread(struct ThreadParam *param);
extern int StartThread(int thid, u_long arg);
extern int GetThreadId(void);
extern int SleepThread(void);
extern int iWakeupThread(int thid);

#endif /* _IOP_KERNEL_H */
