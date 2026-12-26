#include "ee_kernel_calls.h"
#include "ee_hw_regs.h"

#define VBLANK_FLAG (1 << EE_INTERRUPT_VBLANK)

char gLibkernlVersion[16] __attribute__((aligned(8))) = "PsIIlibkernl144";
int gConsoleReady __attribute__((section(".data"))) = 0;

void VSync(void)
{
    volatile unsigned int *status = EE_INTC_STAT;

    *status = VBLANK_FLAG;
    while (!(*status & VBLANK_FLAG))
        ;
    *status = VBLANK_FLAG;
}

/* The same with the kernel's own flag; returns the GS status that it stored with it. */
long VSync2(void)
{
    volatile unsigned int *status;
    struct {
        volatile int flag;
        volatile long result;
    } sync;

    SetVSyncFlag((int *)&sync.flag, &sync.result);
    status = EE_INTC_STAT;
    sync.flag = 0;
    *status = VBLANK_FLAG;
    while (!(*status & VBLANK_FLAG) && !sync.flag)
        ;
    *status = VBLANK_FLAG;
    return sync.result;
}

/* The files of the C library: only the console exists. */
int write(int fd, const char *buf, int len)
{
    if (fd == 1 || fd == 2) {
        if (!gConsoleReady) {
            if (!sceTtyInit())
                return -1;
            gConsoleReady = 1;
        }
        return sceTtyWrite(buf, len);
    }
    return -1;
}

int read(int fd, char *buf, int len)
{
    if (fd == 0) {
        if (!gConsoleReady) {
            if (!sceTtyInit())
                return -1;
            gConsoleReady = 1;
        }
        return sceTtyRead(buf, len);
    }
    return -1;
}

int open(void)
{
    *__errno() = 5; /* EIO */
    return -1;
}
