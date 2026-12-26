#include "ee_vu0.h"
#include "pgl_context.h"

struct PglPacket *pglAppendGIFPacket(int qwc)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *tag = ctx->packet;
    struct PglPacket *packet;

    if (qwc) {
        PGL_DIRECT_TAG(tag, qwc);
        ctx->packet = tag + (qwc + 1);
    }
    packet = tag + 1;
    if (ctx->packetEnd < ctx->packet) {
        PGL_ERROR("pglAppendGIFPacket", "DMA buffer exhausted");
    }
    return packet;
}

void pglColorPacked(unsigned int color)
{
    struct PglContext *ctx = &gPglContext;

    ctx->color = color;
    /* Expand RGBA to words and round each channel to the GS range 0..128. */
    ctx->texturedColor = vu0ScaleColorToGs128(color);
    if (ctx->colorMaterial)
        pglApplyColorMaterial(ctx->colorMaterialFace, ctx->colorMaterialProperty, color);
}
