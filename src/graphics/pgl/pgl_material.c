#include "ee_vu0.h"
#include "pgl_context.h"

void pglMaterial(struct PglContext *ctx, int face, int property, u_long128 value)
{
    switch (property) {
    case PGL_AMBIENT:
        *(u_long128 *)ctx->material[face].ambient = value;
        break;
    case PGL_DIFFUSE:
        *(u_long128 *)ctx->material[face].diffuse = value;
        break;
    case PGL_AMBIENT_AND_DIFFUSE:
        *(u_long128 *)ctx->material[face].ambient = value;
        *(u_long128 *)ctx->material[face].diffuse = value;
        break;
    case PGL_SPECULAR:
        *(u_long128 *)ctx->material[face].specular = value;
        break;
    case PGL_EMISSION:
        *(u_long128 *)ctx->material[face].emission = value;
        break;
    default:
        printf("%s: Invalid enumerate.\n", "pglMaterial");
        break;
    }
    ctx->lightState |= PGL_LIGHT_COLORS_CHANGED;
}

void pglApplyColorMaterial(int face, int property, unsigned int color)
{
    struct PglContext *ctx = &gPglContext;

    if (property == PGL_SHININESS) {
        pglSetShininess(ctx, face, color);
    } else {
        u_long128 rgba;

        /* Unpack the four bytes and multiply them by 1/255. */
        rgba = vu0UnpackRgbaUnit(color);
        /* The original changes the front material for the back face, too. */
        if (face & PGL_FRONT)
            pglMaterial(ctx, 0, property, rgba);
        if (!(face & PGL_BACK))
            return;
        pglMaterial(ctx, 0, property, rgba);
    }
}
