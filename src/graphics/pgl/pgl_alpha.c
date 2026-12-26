#include "pgl_context.h"

void pglAlphaFunc(unsigned int func, float ref)
{
    struct PglContext *ctx = &gPglContext;
    float scaled;

    if (func & ~7)
        PGL_ERROR("pglAlphaFunc", "Invalid enumerate");
    ctx->test.atst = func;
    scaled = clampFloat(ref * 128.0f, 255.0f, 0.0f);
    __asm__ volatile ("cvt.w.s %0, %0" : "+f"(scaled));
    ctx->test.aref = eeFloatToIntBits(scaled);
    ctx->dirty |= PGL_DIRTY_TEST;
}

void pglBlendFunc(unsigned int mode, float ref)
{
    struct PglContext *ctx = &gPglContext;
    float scaled;

    ctx->alpha.mode = mode;
    scaled = clampFloat(ref * 128.0f, 255.0f, 0.0f);
    __asm__ volatile ("cvt.w.s %0, %0" : "+f"(scaled));
    ctx->alpha.fix = eeFloatToIntBits(scaled);
    ctx->dirty |= PGL_DIRTY_ALPHA;
}

void pglDestinationAlphaFunc(unsigned int func, float ref)
{
    struct PglContext *ctx = &gPglContext;

    if (ref != 0.5f)
        printf("%s: Unsupported ref value.\n", "pglDestinationAlphaFunc");
    if (func == PGL_GEQUAL)
        ctx->test.datm = 1;
    else if (func == PGL_LESS)
        ctx->test.datm = 0;
    else
        printf("%s: Unsupported function.\n", "pglDestinationAlphaFunc");
    ctx->dirty |= PGL_DIRTY_TEST;
}

void pglColorMask(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    unsigned int mask = 0;
    if (r)
        mask |= 0x000000ff;
    if (g)
        mask |= 0x0000ff00;
    if (b)
        mask |= 0x00ff0000;
    if (a)
        mask |= 0xff000000;
    pglSetFrameMask(mask);
}

void pglSetFrameMask(unsigned int mask)
{
    struct PglContext *ctx = &gPglContext;
    ctx->frameReg.mask = ~mask;
    ctx->dirty |= PGL_DIRTY_FRAME;
}

void pglDepthMask(unsigned char enable)
{
    struct PglContext *ctx = &gPglContext;

    ctx->depthWriteDisabled = !enable;
    if (ctx->depthTest) {
        ctx->zbuf.zmsk = ctx->depthWriteDisabled;
        ctx->dirty |= PGL_DIRTY_ZBUF;
    }
}
