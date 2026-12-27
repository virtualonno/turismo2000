/* Alpha test, blending, destination alpha test, and color/depth write-mask controls. */
#include "pgl_context.h"

/* Configures GS TEST.ATST and scales ref (1.0 -> 0x80) into TEST.AREF. */
void pglAlphaFunc(unsigned int func, float ref)
{
    struct PglContext *ctx = &gPglContext;
    float scaled;

    if (func & ~7)
        PGL_ERROR("pglAlphaFunc", "Invalid enumerate");
    ctx->test.atst = func;
    scaled = clampFloat(ref * 128.0f, 255.0f, 0.0f);
    ctx->test.aref = eeFloatToInt(scaled);
    ctx->dirty |= PGL_DIRTY_TEST;
}

/* Sets GS ALPHA blend mode and scales the fixed blend factor (1.0 -> 0x80). */
void pglBlendFunc(unsigned int mode, float ref)
{
    struct PglContext *ctx = &gPglContext;
    float scaled;

    ctx->alpha.mode = mode;
    scaled = clampFloat(ref * 128.0f, 255.0f, 0.0f);
    ctx->alpha.fix = eeFloatToIntBits(eeConvertFloatToWord(scaled));
    ctx->dirty |= PGL_DIRTY_ALPHA;
}

/* Configures GS destination alpha test (TEST.DATM) for the 0.5 threshold. */
void pglDestinationAlphaFunc(unsigned int func, float ref)
{
    struct PglContext *ctx = &gPglContext;

    if (ref != 0.5f)
        PGL_ERROR("pglDestinationAlphaFunc", "Unsupported ref value");
    if (func == PGL_GEQUAL)
        ctx->test.datm = 1;
    else if (func == PGL_LESS)
        ctx->test.datm = 0;
    else
        PGL_ERROR("pglDestinationAlphaFunc", "Unsupported function");
    ctx->dirty |= PGL_DIRTY_TEST;
}

/* Packs per-channel write enables into an ABGR mask and updates FRAME.FBMSK. */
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

/* Writes the bitwise complement of mask into GS FRAME.FBMSK (1 inhibits writes). */
void pglSetFrameMask(unsigned int mask)
{
    struct PglContext *ctx = &gPglContext;
    ctx->frameReg.mask = ~mask;
    ctx->dirty |= PGL_DIRTY_FRAME;
}

/* Enables or inhibits Z-buffer writes and syncs ZBUF.ZMSK while depth test is active. */
void pglDepthMask(unsigned char enable)
{
    struct PglContext *ctx = &gPglContext;

    ctx->depthWriteDisabled = !enable;
    if (ctx->depthTest) {
        ctx->zbuf.zmsk = ctx->depthWriteDisabled;
        ctx->dirty |= PGL_DIRTY_ZBUF;
    }
}
