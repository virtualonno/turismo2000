#ifndef EE_HW_REGS_H
#define EE_HW_REGS_H

#include <eetypes.h>
#include <eeregs.h>

/* Emotion Engine hardware registers omitted from or typed more narrowly in
   Sony PS2 SDK <eeregs.h>. */
#define EE_INTC_STAT    ((volatile unsigned int *)0x1000f000)
#define EE_SIO_ISR      ((volatile unsigned int *)0x1000f130)
#define EE_SIO_TXFIFO   ((volatile unsigned char *)0x1000f180)
#define EE_SCRATCHPAD   ((void *)0x70000000)

/* Causes of AddIntcHandler and EnableIntc. */
enum { EE_INTERRUPT_VBLANK = 2, EE_INTERRUPT_VIF1 = 5 };

/* The control register of a DMA channel, Dn_CHCR. The start bit stays set until the transfer is
   over. */
#define EE_DMA_FROM_MEMORY  0x001
#define EE_DMA_CHAIN        0x004       /* the tags of a chain say what to send */
#define EE_DMA_START        0x100

/* The channel behind D3_CHCR, for the kernel's calls and the bits of D_STAT. */
enum { EE_DMA_CHANNEL_FROM_IPU = 3 };

/* In the status register of the processor. */
#define EE_STATUS_INTERRUPTS    0x10000

/* Memory as the DMA controller addresses it, and its alias that bypasses the cache. */
#define EE_PHYSICAL(address)    ((unsigned int)(address) & 0x0fffffff)
#define EE_UNCACHED(address)    ((void *)(EE_PHYSICAL(address) | 0x20000000))
#define EE_DMA_SCRATCHPAD       0x80000000      /* in an address: it is in the scratchpad */

/* 64-bit and 128-bit views of EE IPU registers (<eeregs.h> types IPU_CMD as
   32-bit u_int and IPU_in_FIFO as 64-bit u_long). */
#define EE_IPU_CMD_64    ((volatile long *)0x10002000)
#define EE_IPU_CTRL_S32  ((volatile int *)0x10002010)
#define EE_IPU_IN_FIFO_Q ((volatile u_long128 *)0x10007010)

/* The commands of the IPU, for the upper bits of IPU_CMD. */
#define EE_IPU_BCLR     0x00000000      /* clear the input FIFO */
#define EE_IPU_BDEC     0x20000000      /* decode a macroblock */
#define EE_IPU_VDEC     0x30000000      /* decode a variable-length code */
#define EE_IPU_FDEC     0x40000000      /* read bits */
#define EE_IPU_SETIQ    0x50000000      /* set the matrix for intra macroblocks */
#define EE_IPU_SETNIQ   0x58000000      /* set the matrix for the others */
#define EE_IPU_SETVQ    0x60000000      /* set the palette */
#define EE_IPU_CSC      0x70000000      /* convert to RGB */
#define EE_IPU_SETTH    0x90000000      /* set the thresholds of the alpha values */
#define EE_IPU_BUSY     0x80000000      /* in IPU_CTRL */

/* Lets VIF1 go on after it has stopped at an interrupt code. */
#define EE_VIF1_RESUME() \
    do { \
        *(unsigned int *)VIF1_FBRST = 8; \
    } while (0)

/* 64-bit views of VIF1/GIF status registers used by pglFinish, and 32-bit view of GS_CSR. */
#define EE_VIF1_STAT_64  ((volatile unsigned long *)0x10003c00)
#define EE_VIF1_FBRST_64 ((unsigned long *)0x10003c10)
#define EE_GIF_STAT_64   ((volatile unsigned long *)0x10003020)
#define EE_GS_CSR_32     ((volatile unsigned int *)0x12001000)

#endif
