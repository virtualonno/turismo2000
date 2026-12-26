#ifndef EE_CPU_H
#define EE_CPU_H

/* Emotion Engine R5900 COP0, synchronization, cache, and prefetch instructions. */

static __inline__ unsigned int eeReadStatus(void)
{
    unsigned int status;
    __asm__ volatile ("mfc0 %0, $12" : "=r"(status));
    return status;
}

static __inline__ void eeEnableInterrupts(void)
{
    __asm__ volatile ("ei");
}

static __inline__ void eeEnableInterruptsBarrier(void)
{
    __asm__ volatile ("ei" : : : "memory");
}

static __inline__ void eeDisableInterruptsPoll(unsigned int mask)
{
    unsigned int status;
    do {
        __asm__ volatile ("di\n\tsync.p\n\tmfc0 %0, $12" : "=r"(status));
    } while (status & mask);
}

static __inline__ int eeDisableInterruptsSave(void)
{
    int enabled;
    __asm__ volatile (
        "mfc0 %0, $12\n\t"
        ".p2align 3\n"
        "1:\n\t"
        "di\n\t"
        "sync.p\n\t"
        "mfc0 $2, $12\n\t"
        ".set noat\n\t"
        "lui $at, 1\n\t"
        "and $2, $2, $at\n\t"
        "and %0, %0, $at\n\t"
        ".set at\n\t"
        "bnez $2, 1b"
        : "=r"(enabled) : : "$2", "memory");
    return enabled;
}

static __inline__ void eeSync(void)
{
    __asm__ volatile ("sync");
}

static __inline__ void eeSyncMemory(void)
{
    __asm__ volatile ("sync" : : : "memory");
}

static __inline__ void eeSyncLoad(void)
{
    __asm__ volatile ("sync.l");
}

static __inline__ void eeSyncLoadMemory(void)
{
    __asm__ volatile ("sync.l" : : : "memory");
}

static __inline__ unsigned int eeReadDCacheTagWay0(int index)
{
    unsigned int tag;
    __asm__ volatile ("sync.l\n\tcache 0x10, 0(%1)\n\tsync.l\n\tmfc0 %0, $28"
                      : "=r"(tag) : "r"(index) : "memory");
    return tag;
}

static __inline__ void eeWritebackDCacheWay0(int index)
{
    __asm__ volatile ("sync.l\n\tcache 0x14, 0(%0)\n\tsync.l"
                      : : "r"(index) : "memory");
}

static __inline__ unsigned int eeReadDCacheTagWay1(int index)
{
    unsigned int tag;
    __asm__ volatile ("sync.l\n\tcache 0x10, 1(%1)\n\tsync.l\n\tmfc0 %0, $28"
                      : "=r"(tag) : "r"(index) : "memory");
    return tag;
}

static __inline__ void eeWritebackDCacheWay1(int index)
{
    __asm__ volatile ("sync.l\n\tcache 0x14, 1(%0)\n\tsync.l"
                      : : "r"(index) : "memory");
}

#define eePrefetchLoad(object) \
    __asm__ volatile ("pref 0, %0" : : "m"(object))

static __inline__ void eePerfCounterInit(unsigned int control)
{
    __asm__ volatile ("mtps $0,0\n\t"
                      "sync.p\n\t"
                      "mtpc $0,0\n\t"
                      "mtpc $0,1\n\t"
                      "mtps %0,0\n\t"
                      "sync.p" : : "r"(control));
}

static __inline__ unsigned long eePerfCounterReadReset0(void)
{
    unsigned long value;
    __asm__ volatile ("mfpc %0,0\n\t"
                      "mtpc $0,0\n\t"
                      "sync.p" : "=r"(value));
    return value;
}

static __inline__ unsigned long eePerfCounterReadReset1(void)
{
    unsigned long value;
    __asm__ volatile ("mfpc %0,1\n\t"
                      "mtpc $0,1\n\t"
                      "sync.p" : "=r"(value));
    return value;
}

#endif
