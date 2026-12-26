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

void pglSetDisplayRect(int dbx, int dby, int width, int height)
{
    struct PglDisplayState *view = &gPglDisplay;

    view->dbx = dbx;
    view->dby = dby;
    view->width = width;
    view->height = height;
    __pglComputeDisplayPtr(view);
}

void pglSetScreenSize(int width, int height)
{
    struct PglDisplayState *display = &gPglDisplay;

    display->screenWidth = width;
    display->screenHeight = height;
    __pglComputeDisplayPtr(display);
}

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

void pglInitDma(void)
{
    /* Written as records: plain words would be stored in another order. */
    struct DmaRegister {
        volatile unsigned int bits;
    } *status, *priority, *control;

    pglResetDmaChannel(PGL_CHANNEL_VIF0, 0x40);
    pglResetDmaChannel(PGL_CHANNEL_VIF1, 0xc0);
    pglResetDmaChannel(PGL_CHANNEL_GIF, 0x80);

    /* Clear the interrupts of the three channels and their masks, take the channels out of
       the priority control and start the controller. */
    status = (struct DmaRegister *)D_STAT;
    priority = (struct DmaRegister *)D_PCR;
    control = (struct DmaRegister *)D_CTRL;
    *status = (struct DmaRegister){status->bits & 0x70007};
    *priority = (struct DmaRegister){priority->bits & 0x7ff8fff8};
    *control = (struct DmaRegister){control->bits | 1};

    gPglDisplay.dmaId[PGL_CHANNEL_VIF0] = AddDmacHandler(PGL_CHANNEL_VIF0, pglDmaHandler, 0);
    gPglDisplay.dmaId[PGL_CHANNEL_VIF1] = AddDmacHandler(PGL_CHANNEL_VIF1, pglDmaHandler, 0);
    gPglDisplay.dmaId[PGL_CHANNEL_GIF] = AddDmacHandler(PGL_CHANNEL_GIF, pglDmaHandler, 0);
    EnableDmac(PGL_CHANNEL_VIF0);
    EnableDmac(PGL_CHANNEL_VIF1);
    EnableDmac(PGL_CHANNEL_GIF);
}

static __inline__ unsigned char readInterruptFlag(const volatile unsigned char *flag)
{
    return *flag;
}

int __pglDMASync(int channel)
{
    int timeout = 0x1000000;

    /* pglDmaHandler clears busy from the interrupt. */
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

void pglSendDmaChain(int channel, const struct PglDmaTag *chain)
{
    struct PglDmaChannel *dma = gPglDmaChannels[channel];
    unsigned int control;

    __pglDMASync(channel);
    gPglDisplay.channel[channel].busy = 1;
    dma->tadr = chain;
    control = dma->chcr;
    dma->qwc = 0;
    /* Clears start, stack depth, mode and direction; what is done with tags stays. */
    dma->chcr = (control & ~0x13f) | (EE_DMA_START | EE_DMA_CHAIN | EE_DMA_FROM_MEMORY);
}

void pglSendDmaBlock(int channel, const unsigned long *data, int qwc)
{
    struct PglDmaChannel *dma = gPglDmaChannels[channel];
    unsigned int control;

    __pglDMASync(channel);
    gPglDisplay.channel[channel].busy = 1;
    dma->qwc = qwc;
    control = dma->chcr;
    dma->madr = data;
    /* The same but for the stack depth, which only chains use. */
    dma->chcr = (control & ~0x10f) | (EE_DMA_START | EE_DMA_FROM_MEMORY);
}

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

    /* MPG encodes a full 256-instruction block with a zero count. */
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
    /* Complete the stack chain before writing back cache lines for DMA. */
    eeSyncMemory();
    FlushCache(0);
    pglSendDmaChain(vu, chain);
    __pglDMASync(vu);
}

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
