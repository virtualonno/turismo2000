/* Face-culling mode selection and VU1 drawing-program reselection. */
#include "pgl_context.h"

void pglCullFace(int face)
{
    struct PglContext *ctx = &gPglContext;

    if (face >= PGL_FRONT && face <= PGL_FRONT_AND_BACK) {
        ctx->cullFace = face;
        pglSelectVuProgram(ctx);
    } else {
        PGL_ERROR("pglCullFace", "Invalid enumerate");
    }
}
