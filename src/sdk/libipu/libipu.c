#include <eetypes.h>
#include <libipu.h>
#include "ee_hw_regs.h"

/* Snapshot the active IPU DMA channels and stop their transfers. */
void sceIpuStopDMA(sceIpuDmaEnv *env)
{
    *D4_CHCR = EE_DMA_FROM_MEMORY;
    env->d4madr = *D4_MADR;
    env->d4tadr = *D4_TADR;
    env->d4qwc = *D4_QWC;
    env->d4chcr = *D4_CHCR;

    while (*IPU_CTRL & 0xf0)            /* the output FIFO is not empty */
        ;

    *D3_CHCR = 0;
    env->d3madr = *D3_MADR;
    env->d3qwc = *D3_QWC;
    env->d3chcr = *D3_CHCR;
    env->ipubp = *IPU_BP;
    env->ipuctrl = *IPU_CTRL;
}

/* Goes back by what stood in the input FIFO, and to the bit where the IPU was. */
void sceIpuRestartDMA(sceIpuDmaEnv *env)
{
    unsigned int bp = env->ipubp & 0x7f;
    unsigned int buffered = ((env->ipubp >> 16) & 3) + ((env->ipubp >> 8) & 15);
    unsigned int madr = env->d4madr - buffered * 16;
    unsigned int qwc = env->d4qwc + buffered;

    if (env->d3madr && env->d3qwc) {
        *D3_MADR = env->d3madr;
        *D3_QWC = env->d3qwc;
        *D3_CHCR = env->d3chcr | EE_DMA_START;
    }
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *IPU_CMD = EE_IPU_BCLR | bp;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    if (madr && qwc) {
        *D4_MADR = madr;
        *D4_TADR = env->d4tadr;
        *D4_QWC = qwc;
        *D4_CHCR = env->d4chcr | EE_DMA_START;
    }
}

/* Query or wait for IPU completion according to mode. */
int sceIpuSync(int mode, u_short timeout)
{
    int busy = 0;

    switch (mode) {
    case 0:
        while (*EE_IPU_CTRL_S32 < 0)
            ;
        busy = 0;
        break;
    case 1:
        busy = *IPU_CTRL >> 31;
        break;
    }
    return busy;
}

char gIpuVersion[16] __attribute__((aligned(16))) = "PsIIlibipu  14";

/* The matrix for intra macroblocks and one quadword of the other, which has only equal values.
   The code loads that quadword again each time it sends it. */
volatile union {
    struct {
        unsigned char intra[64];
        unsigned char nonIntra[16];
    } bytes;
    u_long128 quadwords[5];
} gIpuInitialMatrices __attribute__((aligned(16))) = {
    {
        {
            8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
            27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
            29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
            35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83
        },
        {
            16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16
        }
    }
};

/* Greys, and at 3, 8, 11 and 14 green, red, blue and white. */
union {
    unsigned short entries[16];
    u_long128 quadwords[2];
} gIpuInitialClut __attribute__((aligned(16))) = {
    {
        0x0000, 0x0421, 0x0842, 0x03e0, 0x1084, 0x14a5, 0x18c6, 0x1ce7,
        0x001f, 0x2529, 0x294a, 0x7c00, 0x318c, 0x35ad, 0x7fff, 0x39ce
    }
};

/* Resets the IPU and loads the default tables. */
void sceIpuInit(void)
{
    *D4_CHCR = EE_DMA_FROM_MEMORY;
    *IPU_CTRL = IPU_CTRL_RST_M;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *IPU_CMD = EE_IPU_BCLR;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices.quadwords[0];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices.quadwords[1];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices.quadwords[2];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices.quadwords[3];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices.quadwords[4];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices.quadwords[4];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices.quadwords[4];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices.quadwords[4];
    *IPU_CMD = EE_IPU_SETIQ;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *IPU_CMD = EE_IPU_SETNIQ;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *EE_IPU_IN_FIFO_Q = gIpuInitialClut.quadwords[0];
    *EE_IPU_IN_FIFO_Q = gIpuInitialClut.quadwords[1];
    *IPU_CMD = EE_IPU_SETVQ;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *IPU_CMD = EE_IPU_SETTH;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *IPU_CTRL = IPU_CTRL_RST_M;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *IPU_CMD = EE_IPU_BCLR;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
}
