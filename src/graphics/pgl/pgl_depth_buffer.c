/* GS ZBUF base/format configuration and depth-scale update for vertex Z. */
#include "pgl_context.h"

void pglDepthBuffer(unsigned int base, unsigned int format)
{
    struct PglContext *ctx = &gPglContext;
    int depth;

    switch (format) {
    case PGL_PSMZ32:
        ctx->depthScale = 4294836224.0f;
        break;
    case PGL_PSMZ24:
        ctx->depthScale = 16776191.0f;
        break;
    case PGL_PSMZ16:
    case PGL_PSMZ16S:
        ctx->depthScale = 65531.0f;
        break;
    default:
        PGL_ERROR("pglDepthBuffer", "Invalid enumerate");
    }
    /* Maximum depth for this Z format; top byte sets vertex fog to 0xff (no fog). */
    depth = eeFloatToInt(ctx->depthScale);
    ctx->vertexDepth = (unsigned int)depth | 0xff000000;
    ctx->zbuf.zbp = base >> 11;
    ctx->zbuf.psm = format;
    gPglContext.dirty |= PGL_DIRTY_ZBUF;
    pglUpdateDepthRange(ctx);
}
