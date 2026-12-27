/* PGL DMA channel control, frame submission, and VU program uploads. */
#include <eetypes.h>
#include <eeregs.h>
#include "ee_cpu.h"
#include "ee_hw_regs.h"
#include "pgl_context.h"
#include "ee_kernel_calls.h"

struct PglDmaChannel *gPglDmaChannels[4] = {
    PGL_DMA_CHANNEL_VIF0,
    PGL_DMA_CHANNEL_VIF1,
    PGL_DMA_CHANNEL_GIF
};

const char *gPglDmaChannelNames[4] = {
    "VIF0",
    "VIF1",
    "GIF"
};

/* Enable or disable the GS display output mask. */
void pglDisplayMask(unsigned char mask)
{
    switch (mask) {
    case 1:
        *GS_PMODE = gPglDisplay.pmode | 2;
        break;
    case 0:
        *GS_PMODE = gPglDisplay.pmode & ~2UL;
        break;
    default:
        PGL_ERROR("pglDisplayMask", "Invalid enumerate");
        break;
    }
}

/* Set the display viewport and recompute its GS pointer. */
void pglSetDisplayRect(int dbx, int dby, int width, int height)
{
    struct PglDisplayState *view = &gPglDisplay;

    view->dbx = dbx;
    view->dby = dby;
    view->width = width;
    view->height = height;
    __pglComputeDisplayPtr(view);
}

/* Set the screen dimensions used for display calculations. */
void pglSetScreenSize(int width, int height)
{
    struct PglDisplayState *display = &gPglDisplay;

    display->screenWidth = width;
    display->screenHeight = height;
    __pglComputeDisplayPtr(display);
}

/* Program the GS display buffer registers from a PGL surface description. */
void pglSetDisplayBuffer(unsigned int base, int format, int width, int height)
{
    struct PglDisplayState *view = &gPglDisplay;

    view->dispfb = (base >> 11) |
        ((unsigned long)((width >> 6) & 63) << 9) |
        ((unsigned long)(format & 15) << 15) |
        ((unsigned long)(view->dbx & 2047) << 32) |
        ((unsigned long)(view->dby & 2047) << 43);

    *GS_PMODE = view->pmode;
    *GS_SMODE2 = view->smode2;
    *GS_DISPFB2 = view->dispfb;
    *GS_DISPLAY2 = view->display;
    *GS_BGCOLOR = view->bgcolor;
}

/* Reset a DMA channel register block and its PGL busy state. */
void pglResetDmaChannel(int channel, unsigned int control)
{
    struct PglDisplayState *state = &gPglDisplay;
    volatile struct PglDmaChannel *dma = gPglDmaChannels[channel];

    dma->chcr = control;
    dma->sadr = 0;
    dma->madr = 0;
    dma->tadr = 0;
    dma->asr0 = 0;
    dma->asr1 = 0;
    state->channel[channel].stopped = state->channel[channel].busy = 0;
}

/* Reset the PGL DMA channels, clear controller state, and install handlers. */
void pglInitDma(void)
{
    struct DmaRegister {
        unsigned int bits;
    } *status, *priority, *control, value;

    pglResetDmaChannel(PGL_CHANNEL_VIF0, 0x40);
    pglResetDmaChannel(PGL_CHANNEL_VIF1, 0xc0);
    pglResetDmaChannel(PGL_CHANNEL_GIF, 0x80);

    status = (struct DmaRegister *)D_STAT;
    priority = (struct DmaRegister *)D_PCR;
    control = (struct DmaRegister *)D_CTRL;
    value.bits = status->bits & 0x70007;
    *status = value;
    value.bits = priority->bits & 0x7ff8fff8;
    *priority = value;
    value.bits = control->bits | 1;
    *control = value;

    gPglDisplay.dmaId[PGL_CHANNEL_VIF0] = AddDmacHandler(PGL_CHANNEL_VIF0, pglDmaHandler, 0);
    gPglDisplay.dmaId[PGL_CHANNEL_VIF1] = AddDmacHandler(PGL_CHANNEL_VIF1, pglDmaHandler, 0);
    gPglDisplay.dmaId[PGL_CHANNEL_GIF] = AddDmacHandler(PGL_CHANNEL_GIF, pglDmaHandler, 0);
    EnableDmac(PGL_CHANNEL_VIF0);
    EnableDmac(PGL_CHANNEL_VIF1);
    EnableDmac(PGL_CHANNEL_GIF);
}

/* Read a volatile DMA interrupt flag. */
static __inline__ unsigned char readInterruptFlag(const volatile unsigned char *flag)
{
    return *flag;
}

/* Wait for a DMA channel or stop it after the timeout expires. */
int __pglDMASync(int channel)
{
    int timeout = 0x1000000;

    while (readInterruptFlag(&gPglDisplay.channel[channel].busy)) {
        if (--timeout < 0) {
            volatile struct PglDmaChannel *dma = gPglDmaChannels[channel];
            while (dma->chcr & EE_DMA_START)
                dma->chcr &= ~EE_DMA_START;
            gPglDisplay.channel[channel].busy = 0;
            printf("%s: %s timeout.\n", "__pglDMASync", gPglDmaChannelNames[channel]);
            return -1;
        }
    }
    return 0;
}

/* Memory-sourced chain transfer on a PGL DMA channel. */
void pglSendDmaChain(int channel, const struct PglDmaTag *chain)
{
    struct PglDmaChannel *dma = gPglDmaChannels[channel];
    unsigned int control;

    __pglDMASync(channel);
    gPglDisplay.channel[channel].busy = 1;
    dma->tadr = chain;
    control = dma->chcr;
    dma->qwc = 0;
    dma->chcr = (control & ~0x13f) | (EE_DMA_START | EE_DMA_CHAIN | EE_DMA_FROM_MEMORY);
}

/* Memory-sourced block transfer on a PGL DMA channel. */
void pglSendDmaBlock(int channel, const unsigned long *data, int qwc)
{
    struct PglDmaChannel *dma = gPglDmaChannels[channel];
    unsigned int control;

    __pglDMASync(channel);
    gPglDisplay.channel[channel].busy = 1;
    dma->qwc = qwc;
    control = dma->chcr;
    dma->madr = data;
    dma->chcr = (control & ~0x10f) | (EE_DMA_START | EE_DMA_FROM_MEMORY);
}

/* Synchronize frame paths and launch the current VIF/GIF DMA chains. */
void pglExecute(struct PglFrameHeader *frame)
{
    struct PglDisplayState *display = &gPglDisplay;
    struct PglContext *ctx = &gPglContext;

    if (!frame) {
        frame = ctx->frameHeader;
        if (!frame) {
            PGL_ERROR("pglExecute", "No current frame");
            return;
        }
    }
    __pglDMASync(PGL_CHANNEL_VIF1);
    __pglDMASync(PGL_CHANNEL_GIF);
    display->gifCount = display->vifCount = 0;
    if (frame->path[0])
        pglSendDmaChain(PGL_CHANNEL_VIF1, (const struct PglDmaTag *)EE_PHYSICAL(frame->path[0]));
    if (frame->path[1])
        pglSendDmaChain(PGL_CHANNEL_GIF, (const struct PglDmaTag *)EE_PHYSICAL(frame->path[1]));
}

/* Chunked VIF MPG transfer for a VU program. */
void pglUploadVuProgram(int vu, int address, int size, const unsigned long *code)
{
    struct PglDmaTag chain[16] __attribute__((aligned));
    struct PglDmaTag *tag;
    int count = ((size + 15) >> 4) * 2;

    if (vu == 0)
        printf("VU0");
    else
        printf("VU1");
    printf(":%d,", count);

    tag = chain;
    while (count) {
        int n = count > 256 ? 256 : count;

        tag->command = PGL_DMA_REF | (n >> 1);
        tag->address = (unsigned int)code;
        tag->vif0 = PGL_VIF_FLUSHE;
        tag->vif1 = PGL_VIF_MPG | ((n & 255) << 16) | address;
        tag++;
        count -= n;
        address += n;
        code += n;
    }
    tag->command = PGL_DMA_END;
    tag->address = 0;
    tag->vif1 = tag->vif0 = PGL_VIF_NOP;
    eeSyncMemory();
    FlushCache(0);
    pglSendDmaChain(vu, chain);
    __pglDMASync(vu);
}

/* Select the VU draw program from culling and clipping state. */
void pglSelectVuProgram(struct PglContext *ctx)
{
    if (ctx->cullFaces) {
        switch ((unsigned int)ctx->cullFace) {
        case PGL_FRONT:
            if (ctx->frontFace == 0)
                ctx->program = PGL_VU_DRAW_BACK;
            else
                ctx->program = PGL_VU_DRAW_FRONT;
            break;
        case PGL_BACK:
            if (ctx->frontFace == 0)
                ctx->program = PGL_VU_DRAW_FRONT;
            else
                ctx->program = PGL_VU_DRAW_BACK;
            break;
        case PGL_FRONT_AND_BACK:
            ctx->program = PGL_VU_DRAW_NONE;
            break;
        }
    } else {
        if (ctx->clipping)
            ctx->program = PGL_VU_DRAW_CLIPPED;
        else
            ctx->program = PGL_VU_DRAW;
    }
}
