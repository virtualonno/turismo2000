/* Builds PGL frame headers, VIF state, and DMA-buffer state for the two rendering paths. */
#include "pgl_context.h"

/* Selects flat or smooth primitive shading in the current context. */
void pglShadeModel(int mode)
{
    struct PglContext *ctx = &gPglContext;

    switch (mode) {
    case PGL_FLAT:
        ctx->prim &= ~PGL_PRIM_SMOOTH;
        break;
    case PGL_SMOOTH:
        ctx->prim |= PGL_PRIM_SMOOTH;
        break;
    default:
        PGL_ERROR("pglShadeModel", "Invalid enumerate");
    }
}

/* Stores the software shading mode and marks lighting state for refresh. */
void pglShadingMode(unsigned char mode)
{
    struct PglContext *ctx = &gPglContext;

    ctx->shadingMode = mode;
    ctx->lightState |= PGL_LIGHT_CHANGES;
}

/* Binds an aligned DMA buffer and initializes packet and scratch bounds. */
void pglDMABuffer(struct PglPacket *buffer, unsigned int size)
{
    struct PglContext *ctx = &gPglContext;

    PGL_CHECK_ALIGNMENT(buffer, "pglDMABuffer");
    PGL_CHECK_ALIGNMENT(size, "pglDMABuffer");
    ctx->bufferSize = size;
    ctx->buffer = buffer;
    ctx->packet = buffer;
    ctx->chainStart = buffer;
    ctx->packetEnd = (struct PglPacket *)((char *)buffer + size);
}

/* Starts a frame, initializes its path headers and VIF state, and resets per-frame counters. */
struct PglFrameHeader *pglNewFrame(void)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet;
    unsigned int *vif;

    if (!ctx->packet) {
        PGL_ERROR("pglNewFrame", "No DMA buffer");
        return 0;
    }
    if (ctx->inFrame) {
        PGL_ERROR("pglNewFrame", "Unclosed frame");
        return 0;
    }
    if (ctx->pathDisabled[0] && ctx->pathDisabled[1]) {
        printf("%s: No valid path.\n", "pglNewFrame");
        ctx->frameHeader = 0;
        return 0;
    }

    /* Initialize the frame header's write-note lists. */
    packet = ctx->packet;
    vif = (unsigned int *)packet;
    vif[2] = 0;
    vif[3] = 0;
    ctx->frameHeader = (struct PglFrameHeader *)packet++;
    if (ctx->pathDisabled[0]) {
        ctx->frameHeader->path[1] = packet;
        ctx->frameHeader->path[0] = 0;
        ctx->tail[0] = ctx->tail[1] = 0;
        ctx->chainStart = packet;
        ctx->packet = packet;
        ctx->path = 1;
    } else {
        if (ctx->pathDisabled[1]) {
            ctx->frameHeader->path[1] = 0;
            ctx->tail[1] = 0;
        } else {
            ctx->frameHeader->path[1] = packet;
            ctx->tail[1] = packet++;
        }
        ctx->frameHeader->path[0] = packet;
        ctx->tail[0] = 0;
        ctx->chainStart = packet;

        /* Initialize VIF state consumed by strip submission. */
        vif = (unsigned int *)packet;
        vif[0] = PGL_DMA_CNT | 1;
        vif[1] = 0;
        vif[2] = PGL_VIF_BASE;
        vif[3] = PGL_VIF_OFFSET | PGL_VU_BUFFER_SIZE;
        vif[4] = PGL_VIF_STCYCL | 0x404;
        vif[5] = PGL_VIF_STMOD;
        vif[6] = PGL_VIF_STMASK;
        vif[7] = PGL_MASK_KEEP_W;
        ctx->packet = packet + 2;
        ctx->vifMask = PGL_MASK_KEEP_W;
        ctx->path = 0;
    }

    ctx->matrixChanged = 1;
    ctx->inFrame = 1;
    ctx->transformSent = 0;
    ctx->fieldEnabled = 0;
    ctx->fieldMode = PGL_FIELD_NONE;
    ctx->vertexCount = 0;
    ctx->primitiveCount = 0;
    return ctx->frameHeader;
}
