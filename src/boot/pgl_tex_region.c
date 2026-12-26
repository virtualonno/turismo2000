#include "pgl_context.h"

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

void pglRequestTextureFlush(void)
{
    gPglContext.dirty |= PGL_DIRTY_TEXFLUSH;
}

void pglSetTexcoordCallback(PglVertexCallback callback)
{
    gPglContext.texcoordCallback = callback;
}
