#include "pgl_context.h"

void pglTexImage(int level, unsigned int base, int format, int width)
{
    struct PglContext *ctx = &gPglContext;

    switch (level) {
    case PGL_TEX_LEVEL_0:
        ctx->tex0.tbp = base >> 6;
        ctx->tex0.tbw = width >> 6;
        ctx->tex0.psm = format;
        pglUpdateTextureAlpha(ctx);
        ctx->dirty |= PGL_DIRTY_TEX0;
        break;
    case PGL_TEX_LEVEL_1:
        ctx->miptbp1.tbp1 = base >> 6;
        ctx->miptbp1.tbw1 = width >> 6;
        ctx->dirty |= PGL_DIRTY_MIPTBP1;
        break;
    case PGL_TEX_LEVEL_2:
        ctx->miptbp1.tbp2 = base >> 6;
        ctx->miptbp1.tbw2 = width >> 6;
        ctx->dirty |= PGL_DIRTY_MIPTBP1;
        break;
    case PGL_TEX_LEVEL_3:
        ctx->miptbp1.tbp3 = base >> 6;
        ctx->miptbp1.tbw3 = width >> 6;
        ctx->dirty |= PGL_DIRTY_MIPTBP1;
        break;
    case PGL_TEX_LEVEL_4:
        ctx->miptbp2.tbp4 = base >> 6;
        ctx->miptbp2.tbw4 = width >> 6;
        ctx->dirty |= PGL_DIRTY_MIPTBP2;
        break;
    case PGL_TEX_LEVEL_5:
        ctx->miptbp2.tbp5 = base >> 6;
        ctx->miptbp2.tbw5 = width >> 6;
        ctx->dirty |= PGL_DIRTY_MIPTBP2;
        break;
    case PGL_TEX_LEVEL_6:
        ctx->miptbp2.tbp6 = base >> 6;
        ctx->miptbp2.tbw6 = width >> 6;
        ctx->dirty |= PGL_DIRTY_MIPTBP2;
        break;
    default:
        printf("%s: Invalid level(%d).\n", "pglTexImage", level);
        break;
    }
}

void pglTexSize(int width, int height)
{
    struct PglContext *ctx = &gPglContext;
    int tw, th;

    for (tw = 1; tw < 10 && (1 << tw) < width; ++tw)
        ;
    for (th = 1; th < 10 && (1 << th) < height; ++th)
        ;
    ctx->tex0.tw = tw;
    ctx->tex0.th = th;
    ctx->dirty |= PGL_DIRTY_TEX0;
}

void pglTexFunction(int function)
{
    struct PglContext *ctx = &gPglContext;

    ctx->tex0.tfx = function;
    ctx->dirty |= PGL_DIRTY_TEX0;
}
