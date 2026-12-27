/* libkernl runtime hooks for VSync, console I/O, and unsupported file calls. */
#include "ee_kernel_calls.h"
#include "ee_hw_regs.h"

#define VBLANK_FLAG (1 << EE_INTERRUPT_VBLANK)

char gLibkernlVersion[16] __attribute__((aligned(8))) = "PsIIlibkernl144";
int gConsoleReady __attribute__((section(".data"))) = 0;

/* Wait for and acknowledge the EE vertical-blank interrupt. */
void VSync(void)
{
    volatile unsigned int *status = EE_INTC_STAT;

    *status = VBLANK_FLAG;
    while (!(*status & VBLANK_FLAG))
        ;
    *status = VBLANK_FLAG;
}

/* Wait for vertical blank or the kernel VSync flag and return its result. */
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

/* Write stdout and stderr through the lazily initialized TTY channel. */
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

/* Read stdin through the lazily initialized TTY channel. */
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

/* Reject file opens with the EIO error used by this runtime. */
int open(void)
{
    *__errno() = 5; /* EIO */
    return -1;
}
