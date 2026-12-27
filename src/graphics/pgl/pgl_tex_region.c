/* Texture clamp region bounds, TEXFLUSH scheduling, and texcoord callback setup. */
#include "pgl_context.h"

/* Sets the GS CLAMP region minimum and maximum along the S (0) or T (1) axis. */
void pglTexRegion(int axis, int min, int max)
{
    struct PglContext *ctx = &gPglContext;

    switch (axis) {
    case 0: /* S */
        ctx->clamp.minu = min;
        ctx->clamp.maxu = max;
        ctx->dirty |= PGL_DIRTY_CLAMP;
        break;
    case 1: /* T */
        ctx->clamp.minv = min;
        ctx->clamp.maxv = max;
        ctx->dirty |= PGL_DIRTY_CLAMP;
        break;
    default:
        PGL_ERROR("pglTexRegion", "Invalid enumerate");
        break;
    }
}

/* Marks GS TEXFLUSH dirty so texture cache is invalidated before the next draw. */
void pglRequestTextureFlush(void)
{
    gPglContext.dirty |= PGL_DIRTY_TEXFLUSH;
}

/* Registers the software texture-coordinate generator callback for strip submission. */
void pglSetTexcoordCallback(PglVertexCallback callback)
{
    gPglContext.texcoordCallback = callback;
}
