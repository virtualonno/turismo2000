/* Updates PGL capability bits and the dependent GS and VU rendering state. */
#include "pgl_context.h"

#define PGL_MARK_LIGHTS(ctx, bits) do { (ctx)->lightState |= (bits); } while (0)

/* Enables a PGL capability and marks or selects the dependent rendering state. */
void pglEnable(unsigned int cap)
{
    struct PglContext *ctx = &gPglContext;
    void (*selectProgram)(struct PglContext *);

    switch (cap) {
    case PGL_VIF_PATH:
        if (ctx->inFrame)
            PGL_ERROR("pglEnable", "Invalid operation");
        else
            ctx->pathDisabled[0] = 0;
        break;
    case PGL_GIF_PATH:
        if (ctx->inFrame)
            PGL_ERROR("pglEnable", "Invalid operation");
        else
            ctx->pathDisabled[1] = 0;
        break;
    case PGL_ALPHA_TEST:
        ctx->test.ate = 1;
        ctx->dirty |= PGL_DIRTY_TEST;
        break;
    case PGL_DESTINATION_ALPHA_TEST:
        ctx->test.date = 1;
        ctx->dirty |= PGL_DIRTY_TEST;
        break;
    case PGL_DEPTH_TEST:
        ctx->depthTest = 1;
        ctx->test.ztst = ctx->depthFunc;
        ctx->zbuf.zmsk = ctx->depthWriteDisabled;
        ctx->test.zte = 1;
        ctx->dirty |= PGL_DIRTY_TEST | PGL_DIRTY_ZBUF;
        break;
    case PGL_BLEND:
        ctx->prim |= PGL_PRIM_BLEND;
        break;
    case PGL_FOG:
        ctx->prim |= PGL_PRIM_FOG;
        break;
    case PGL_ANTIALIASING:
        ctx->prim |= PGL_PRIM_ANTIALIAS;
        break;
    case PGL_TEXTURE:
        ctx->prim |= PGL_PRIM_TEXTURE;
        break;
    case PGL_DITHER:
        ctx->dthe.enable = 1;
        ctx->dirty |= PGL_DIRTY_DTHE;
        break;
    case PGL_GENERATE_TEXCOORDS:
        ctx->generateTexcoords = 1;
        break;
    case PGL_GENERATE_COLORS:
        ctx->generateColors = 1;
        break;
    case PGL_COLOR_CLAMP:
        ctx->colclamp.enable = 1;
        ctx->dirty |= PGL_DIRTY_COLCLAMP;
        break;
    case PGL_COLOR_MATERIAL:
        ctx->colorMaterial = 1;
        break;
    case PGL_LIGHTING:
        PGL_MARK_LIGHTS(ctx, PGL_LIGHTING_ENABLED);
        break;
    case PGL_LIGHT0: case PGL_LIGHT0 + 1: case PGL_LIGHT0 + 2: case PGL_LIGHT0 + 3:
    case PGL_LIGHT0 + 4: case PGL_LIGHT0 + 5: case PGL_LIGHT0 + 6: case PGL_LIGHT0 + 7:
        ctx->lights[cap - PGL_LIGHT0].enabled = 1;
        PGL_MARK_LIGHTS(ctx, PGL_LIGHT_LIST_CHANGED);
        break;
    case PGL_NORMALIZE:
        ctx->normalize = 1;
        break;
    case PGL_CULL_FACE:
        ctx->cullFaces = 1;
        selectProgram = pglSelectVuProgram;
        selectProgram(ctx);
        break;
    case PGL_CLIPPING:
        ctx->clipping = 1;
        selectProgram = pglSelectVuProgram;
        selectProgram(ctx);
        break;
    case PGL_UNUSED_16:
        ctx->unused46 = 1;
        break;
    case PGL_GUARD_BAND:
        ctx->exactClipping = 0;
        break;
    case PGL_TRIANGLE_FAN:
        ctx->triangleFan = 1;
        break;
    default:
        PGL_ERROR("pglEnable", "Invalid enumerate");
        break;
    }
}
