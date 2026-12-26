#include <eetypes.h>
#include <libipu.h>
#include "ee_hw_regs.h"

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

/* The matrix for intra macroblocks and one quadword of the other, which has only equal values.
   The code loads that quadword again each time it sends it. */
extern volatile u_long128 gIpuInitialMatrices[];
extern u_long128 gIpuInitialClut[];     /* greys, and red, green, blue and white */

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
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices[0];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices[1];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices[2];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices[3];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices[4];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices[4];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices[4];
    *EE_IPU_IN_FIFO_Q = gIpuInitialMatrices[4];
    *IPU_CMD = EE_IPU_SETIQ;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *IPU_CMD = EE_IPU_SETNIQ;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *EE_IPU_IN_FIFO_Q = gIpuInitialClut[0];
    *EE_IPU_IN_FIFO_Q = gIpuInitialClut[1];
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
