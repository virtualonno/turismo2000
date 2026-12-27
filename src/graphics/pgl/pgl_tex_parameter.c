/* GS texture sampling, wrap, mipmap LOD, and alpha-expansion parameter updates. */
#include "pgl_context.h"

void pglTexParameter(int param, int value)
{
    struct PglContext *ctx = &gPglContext;

    switch (param) {
    case PGL_TEXTURE_HAS_ALPHA:
        ctx->tex0.tcc = value;
        ctx->dirty |= PGL_DIRTY_TEX0;
        break;
    case PGL_TEXTURE_FUNCTION:
        ctx->tex0.tfx = value;
        ctx->dirty |= PGL_DIRTY_TEX0;
        break;
    case PGL_TEXTURE_MIN_FILTER:
        ctx->tex1.mmin = value;
        ctx->dirty |= PGL_DIRTY_TEX1;
        break;
    case PGL_TEXTURE_MAG_FILTER:
        ctx->tex1.mmag = value;
        ctx->dirty |= PGL_DIRTY_TEX1;
        break;
    case PGL_TEXTURE_WRAP_S:
        ctx->clamp.wms = value;
        ctx->dirty |= PGL_DIRTY_CLAMP;
        break;
    case PGL_TEXTURE_WRAP_T:
        ctx->clamp.wmt = value;
        ctx->dirty |= PGL_DIRTY_CLAMP;
        break;
    case PGL_TEXTURE_LOD_FIXED:
        ctx->tex1.lcm = value;
        ctx->dirty |= PGL_DIRTY_TEX1;
        break;
    case PGL_TEXTURE_MAX_LEVEL:
        ctx->tex1.mxl = value;
        ctx->dirty |= PGL_DIRTY_TEX1;
        break;
    case PGL_TEXTURE_LOD_K:
        ctx->tex1.k = value;
        ctx->dirty |= PGL_DIRTY_TEX1;
        break;
    case PGL_TEXTURE_LOD_L:
        ctx->tex1.l = value;
        ctx->dirty |= PGL_DIRTY_TEX1;
        break;
    case PGL_TEXTURE_ALPHA0:
        ctx->texa.ta0 = value;
        ctx->dirty |= PGL_DIRTY_TEXA;
        break;
    case PGL_TEXTURE_ALPHA1:
        ctx->texa.ta1 = value;
        ctx->dirty |= PGL_DIRTY_TEXA;
        break;
    case PGL_TEXTURE_BLACK_TRANSPARENT:
        ctx->texa.aem = value;
        ctx->dirty |= PGL_DIRTY_TEXA;
        break;
    default:
        PGL_ERROR("pglTexParameter", "Invalid enumerate");
        break;
    }
}
