#include "pgl_context.h"
#include "ee_cpu.h"
#include "ee_hw_regs.h"
#include "ee_kernel_calls.h"
#include "ee_vu0.h"

extern const char kPglPathName[];

static inline void pglDisableInterrupts(void)
{
    eeDisableInterruptsPoll(EE_STATUS_INTERRUPTS);
}

void pglPath(unsigned int path)
{
    struct PglContext *ctx = &gPglContext;

    if (path > 1)
        PGL_ERROR(kPglPathName, "Invalid enumerate");
    if (path == ctx->path)
        return;
    if (!ctx->inFrame) {
        ctx->path = path;
        return;
    }
    if ((ctx->pathDisabled[0] && path == 0) || (ctx->pathDisabled[1] && path == 1)) {
        PGL_ERROR(kPglPathName, "Invalid path");
    } else {
        if (!ctx->path) {
            pglLinkChain(ctx->tail[0], ctx);
            ctx->tail[0] = ctx->packet;
            ctx->chainStart = ++ctx->packet;
        } else {
            pglLinkChain(ctx->tail[1], ctx);
            ctx->tail[1] = ctx->packet;
            ctx->chainStart = ++ctx->packet;
        }
        if (!path)
            ctx->prim &= ~PGL_PRIM_CONTEXT_2;
        else
            ctx->prim |= PGL_PRIM_CONTEXT_2;
        ctx->path = path;
    }
}

unsigned int pglGetPath(void)
{
    return gPglContext.path;
}

void pglAppendInterruptTag(unsigned int id)
{
    struct PglContext *ctx = &gPglContext;
    struct PglDmaTag *tag;

    if (ctx->dirty & PGL_DIRTY_SHARED)
        pgluFlushRegisters();
    if (!ctx->path) {
        tag = (struct PglDmaTag *)ctx->packet;
        tag->command = PGL_DMA_CNT;
        tag->address = 0;
        tag->vif0 = PGL_VIF_NOP;
        tag->vif1 = id | (PGL_INTERRUPT | PGL_VIF_FLUSHA);
        ctx->packet = (struct PglPacket *)(tag + 1);
    } else {
        tag = (struct PglDmaTag *)ctx->packet;
        tag->command = id | (PGL_INTERRUPT | PGL_DMA_CNT);
        tag->address = 0;
        tag->vif0 = PGL_VIF_NOP;
        tag->vif1 = PGL_VIF_NOP;
        ctx->packet = (struct PglPacket *)(tag + 1);
    }
}

void pglFinish(void)
{
    struct PglDisplayState *state;
    unsigned int status;
    int timeout = 0x1000000;

    __pglDMASync(PGL_CHANNEL_VIF1);
    __pglDMASync(PGL_CHANNEL_GIF);
    /* The three waits share one timeout: for VIF1 to be idle with an empty FIFO, for the
       program of VU1 and for the GIF. What does not finish in time is reset. */
    while (*EE_VIF1_STAT_64 & 0x1f000003) {
        if (--timeout < 0) {
            *EE_VIF1_FBRST_64 = 1;
            printf("%s: VIF1 timeout.\n", "pglFinish");
        }
    }
    status = vu0ReadVpuStat();
    while (status & 0x100) {
        if (--timeout < 0) {
            status = vu0ReadFbrst();
            status |= 0x200;
            vu0WriteFbrst(status);
            PGL_ERROR("pglFinish", "VU1 timeout");
        }
        status = vu0ReadVpuStat();
    }
    while (*EE_GIF_STAT_64 & 0xc00) {
        if (--timeout < 0) {
            printf("%s: GIF timeout. (%x)\n", "pglFinish", *(unsigned long *)GIF_STAT);
            *(unsigned int *)GIF_CTRL = 1;
            *(unsigned int *)GIF_MODE = 4;
        }
    }
    state = &gPglDisplay;
    if (state->interrupt) {
        printf("%s: Unknown VIF interrupt detected. %08x\n", "pglFinish", state->interrupt);
        state->interrupt = 0;
    }
}

void pglWaitVBlank(void)
{
    struct PglWaiter waiter, *prev, *p;
    struct PglDisplayState *queue = &gPglDisplay;
    int id = GetThreadId();

    waiter.id = id;
    pglDisableInterrupts();
    waiter.next = queue->waiters;
    queue->waiters = &waiter;
    eeEnableInterrupts();
    CancelWakeupThread(id);
    SleepThread();
    pglDisableInterrupts();
    prev = 0;
    for (p = queue->waiters; p; p = p->next) {
        if (p->id == id) {
            if (prev)
                prev->next = p->next;
            else
                queue->waiters = p->next;
            break;
        }
    }
    eeEnableInterrupts();
}

int pglSyncFrames(int frames)
{
    struct PglContext *ctx = &gPglContext;
    struct PglDisplayState *timing = &gPglDisplay;
    unsigned long previous;
    int wait;
    if (!frames)
        return timing->frames;
    previous = timing->last;
    wait = frames > 0 ? frames - 1 : -frames;
    while (timing->frames - previous < wait)
        pglWaitVBlank();
    if (frames > 0) {
        volatile unsigned long *framesPtr = &timing->frames;
        pglWaitVBlank();
        timing->last = *framesPtr;
    } else {
        timing->last += wait;
    }
    if (timing->interlace == PGL_INTERLACED)
        ctx->field = timing->parity;
    else
        ctx->field = 0;
    return timing->frames - previous;
}

void pglSetAccumFrame(unsigned int base, int format, int width, int height)
{
    int fixedHeight = height << 4;
    int x = (2048 - (width >> 1)) << 4;
    int y = (2048 - (height >> 1)) << 4;
    struct PglContext *ctx = &gPglContext;

    ctx->accum.end.xy.x = x + (width << 4);
    ctx->accum.end.xy.y = y + fixedHeight;
    ctx->accum.base = base >> 6;
    ctx->accum.stride = width >> 6;
    ctx->accum.width = width;
    ctx->accum.height = height;
    ctx->accum.start.xy.x = x;
    ctx->accum.start.xy.y = y;
    ctx->accum.format = format;
}

void pglSetDrawFrame(unsigned int base, unsigned int format, int width, int height)
{
    struct PglContext *ctx = &gPglContext;
    int x = (2048 - (width >> 1)) << 4;
    int y = (2048 - (height >> 1)) << 4;

    ctx->frame.width = width;
    ctx->frame.height = height;
    ctx->frame.start.xy.x = x;
    ctx->frame.start.xy.y = y;
    ctx->frame.end.xy.x = x + (width << 4);
    ctx->frame.end.xy.y = y + (height << 4);
    ctx->frame.base = base >> 6;
    ctx->frame.stride = width >> 6;
    ctx->frame.format = format;
    ctx->frameReg.base = base >> 11;
    ctx->frameReg.width = width >> 6;
    ctx->frameReg.format = format;
    ctx->offset.x = x;
    ctx->offset.y = y;
    ctx->dirty |= PGL_DIRTY_FRAME | PGL_DIRTY_XYOFFSET;
    ctx->fieldEnabled = 0;
    pglViewport(0, 0, width, height);
}

void pglUpdateDepthRange(struct PglContext *ctx)
{
    float scale = (ctx->depthNear - ctx->depthFar) * ctx->depthScale * 0.5f;
    float bias =
        (1.0f - (ctx->depthNear + ctx->depthFar) * 0.5f) * ctx->depthScale + 1.0f + ctx->depthBias;
    int lane;

    EE_VU0_STORE_DEPTH_Z_I(scale, PGL_VU0_SCALE, lane);
    EE_VU0_STORE_DEPTH_Z_NI(bias, PGL_VU0_OFFSET, lane);
    ctx->transformSent = 0;
}
