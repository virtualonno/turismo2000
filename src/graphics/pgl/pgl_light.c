/* Per-light vector and scalar property dispatch for PGL_LIGHT0..PGL_LIGHT0+7. */
#include "pgl_context.h"

void pglLightfv(unsigned int light, unsigned int property, const float *params)
{
    struct PglContext *ctx = &gPglContext;

    if (light < PGL_LIGHT0 || light > PGL_LIGHT0 + 7) {
        PGL_ERROR("pglLightfv", "Invalid enumerate");
        return;
    }
    switch (property) {
    case PGL_AMBIENT:
    case PGL_DIFFUSE:
    case PGL_SPECULAR:
    case PGL_SPOT_DIRECTION:
    case PGL_POSITION: {
        u_long128 vector = pglLoadVector(params);

        pglSetLightVector(ctx, &ctx->lights[light - PGL_LIGHT0], property, vector);
        break;
    }
    case PGL_SPOT_EXPONENT:
    case PGL_SPOT_CUTOFF:
    case PGL_CONSTANT_ATTENUATION:
    case PGL_LINEAR_ATTENUATION:
    case PGL_QUADRATIC_ATTENUATION:
        pglSetLightScalar(ctx, &ctx->lights[light - PGL_LIGHT0], property, params[0]);
        break;
    default:
        PGL_ERROR("pglLightfv", "Invalid enumerate");
        break;
    }
}
