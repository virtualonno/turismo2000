/* GS TEX0.TCC update selecting vertex alpha vs. texture alpha for indexed textures. */
#include "pgl_context.h"

void pglUpdateTextureAlpha(struct PglContext *ctx)
{
    if (ctx->alphaTextureMode != 1) {
        ctx->tex0.tcc = 1;
        return;
    }

    /* Indexed texture formats take their color from the palette. */
    switch (ctx->tex0.psm) {
    case PGL_PSMT8:
    case PGL_PSMT4:
    case PGL_PSMT8H:
    case PGL_PSMT4HL:
    case PGL_PSMT4HH:
        ctx->tex0.tcc = 0;
        break;
    default:
        ctx->tex0.tcc = 1;
        break;
    }
}
