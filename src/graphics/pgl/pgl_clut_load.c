/* GS TEX2 CLUT reload configuration from TEX0 or fixed 16/256-color palettes. */
#include "pgl_context.h"

void pglClutLoad(int mode)
{
    struct PglContext *ctx = &gPglContext;

    switch (mode) {
    case PGL_CLUT_LOAD_TEX0:
        ctx->tex2.psm = ctx->tex0.psm;
        ctx->tex2.csa = ctx->tex0.csa;
        break;
    case PGL_CLUT_LOAD_16_CURRENT:
        ctx->tex2.psm = PGL_PSMT4;
        ctx->tex2.csa = ctx->tex0.csa;
        break;
    case PGL_CLUT_LOAD_16_FIRST:
        ctx->tex2.psm = PGL_PSMT4;
        ctx->tex2.csa = 0;
        break;
    case PGL_CLUT_LOAD_256_CURRENT:
        ctx->tex2.psm = PGL_PSMT8;
        ctx->tex2.csa = ctx->tex0.csa;
        break;
    case PGL_CLUT_LOAD_256_FIRST:
        ctx->tex2.psm = PGL_PSMT8;
        ctx->tex2.csa = 0;
        break;
    default:
        PGL_ERROR("pglClutLoad", "Invalid enumerate");
    }
    ctx->dirty |= PGL_DIRTY_TEX2 | PGL_DIRTY_TEX0;
}
