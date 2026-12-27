#ifndef EE_KERNEL_CALLS_H
#define EE_KERNEL_CALLS_H

#include <eekernel.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Kernel syscall entry points wrapped by libkernl's interrupt/alarm routines. */
void SetVSyncFlag(int *flag, volatile long *result);
int _DisableIntc(int channel);
int _EnableIntc(int channel);
int _DisableDmac(int channel);
int _EnableDmac(int channel);
int _SetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void *), void *arg);
int _ReleaseAlarm(int id);
int _iEnableIntc(int channel);
int _iDisableIntc(int channel);
int _iEnableDmac(int channel);
int _iDisableDmac(int channel);
int _iSetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void *), void *arg);
int _iReleaseAlarm(int id);

/* Internal libkernl/newlib runtime entry points omitted from <eekernel.h>. */
int *__errno(void);
void kprintf(const char *fmt, ...);
int sceTtyInit(void);
int sceTtyRead(char *destination, int length);
int sceTtyWrite(const char *src, int len);
int sceSifInitIopHeap(void);

#ifdef __cplusplus
}
#endif

/* The last thing that an interrupt handler does: interrupts go back on. */
#define EE_EXIT_HANDLER() \
    do { \
        __asm__ volatile ("ei"); \
    } while (0)

#endif
