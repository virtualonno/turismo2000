#include "pgl_context.h"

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

void pglShadingMode(unsigned char mode)
{
    struct PglContext *ctx = &gPglContext;

    ctx->shadingMode = mode;
    ctx->lightState |= PGL_LIGHT_CHANGES;
}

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

    /* The first quadword is the header of the frame, whose two lists of notes are empty. */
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

        /* The state of the interface that the strips expect. */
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
