/* Float-vector material property entry point for shininess and RGBA terms. */
#include "pgl_context.h"

void pglMaterialfv(int face, int property, const float *params)
{
    struct PglContext *ctx = &gPglContext;

    if (property == PGL_SHININESS) {
        pglSetShininess(ctx, face, params[0]);
    } else {
        u_long128 rgba = pglLoadVector(params);

        /* The original changes the front material for the back face, too. */
        if (face & PGL_FRONT)
            pglMaterial(ctx, 0, property, rgba);
        if (!(face & PGL_BACK))
            return;
        pglMaterial(ctx, 0, property, rgba);
    }
}
