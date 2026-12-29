#ifndef IOP_INTRMAN_H
#define IOP_INTRMAN_H

#include "iop/types.h"

#define NEXT_DISABLE     0
#define NEXT_ENABLE      1

#define HTYPE_ASM        0
#define HTYPE_C          1
#define HTYPE_FULL       2

enum INUM {
    INUM_VBLANK = 0, INUM_GM, INUM_CDROM, INUM_DMA,
    INUM_RTC0, INUM_RTC1, INUM_RTC2, INUM_SIO0,
    INUM_SIO1, INUM_SPU, INUM_PIO, INUM_EVBLANK,
    INUM_DVD, INUM_PCMCIA, INUM_RTC3, INUM_RTC4,
    INUM_RTC5, INUM_SIO2, INUM_HTR0, INUM_HTR1,
    INUM_HTR2, INUM_HTR3, INUM_USB, INUM_EXTR,
    INUM_FWRE, INUM_FDMA,
    INUM_DMA_0 = 32, INUM_DMA_1, INUM_DMA_2, INUM_DMA_3,
    INUM_DMA_4 = 36, INUM_DMA_5, INUM_DMA_6, INUM_DMA_BERR,
    INUM_DMA_7 = 40, INUM_DMA_8, INUM_DMA_9, INUM_DMA_10,
    INUM_DMA_11, INUM_DMA_12,
    INUM_MAX = 64
};

#define IOP_IRQ_SPU      9
#define IOP_IRQ_SIO2     17
#define IOP_IRQ_USB      22
#define IOP_IRQ_ILINK    24
#define IOP_IRQ_DMA_SPU  36
#define IOP_IRQ_DMA_SPU2 40

#define IMODE_DMA_IRM    0x100
#define IMODE_DMA_IQE    0x200

typedef int (*intr_handler)(void *);

extern int RegisterIntrHandler(int irq, int mode, intr_handler handler, void *arg);
extern int ReleaseIntrHandler(int irq);
extern int EnableIntr(int irq);
extern int DisableIntr(int irq, int *res);
extern int CpuDisableIntr();
extern int CpuEnableIntr();
extern int CpuSuspendIntr(int *oldstat);
extern int CpuResumeIntr(int oldstat);
extern int QueryIntrContext(void);

#endif /* IOP_INTRMAN_H */
