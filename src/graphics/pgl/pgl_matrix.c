#include "ee_vu0.h"
#include "pgl_context.h"

void pglMatrixMode(unsigned int mode)
{
    struct PglContext *ctx = &gPglContext;

    if (ctx->matrixMode == mode)
        return;

    vu0Nop();
    switch (ctx->matrixMode) {
    case PGL_MODELVIEW:
        EE_VU0_STORE_CUR_MATRIX(PGL_VU0_MODELVIEW);
        break;
    case PGL_PROJECTION:
        EE_VU0_STORE_CUR_MATRIX(PGL_VU0_PROJECTION);
        break;
    case PGL_TEXTURE_MATRIX:
        EE_VU0_STORE_CUR_MATRIX(PGL_VU0_TEXTURE);
        break;
    }
    switch (mode) {
    case PGL_MODELVIEW:
        EE_VU0_LOAD_CUR_MATRIX(PGL_VU0_MODELVIEW);
        break;
    case PGL_PROJECTION:
        EE_VU0_LOAD_CUR_MATRIX(PGL_VU0_PROJECTION);
        break;
    case PGL_TEXTURE_MATRIX:
        EE_VU0_LOAD_CUR_MATRIX(PGL_VU0_TEXTURE);
        break;
    default:
        printf("%s: Invalid enumerate.\n", "pglMatrixMode");
        break;
    }
    ctx->matrixMode = mode;
}

void pglPushMatrix(void)
{
    /* The original has the texts of these messages, but no code that prints them. */
    if (0) {
        printf("%s: Stack overflow. (MODELVIEW)\n", "pglPushMatrix");
        printf("%s: Stack overflow. (PROJECTION)\n", "pglPushMatrix");
        printf("%s: Stack overflow. (TEXTURE)\n", "pglPushMatrix");
    }
    /* The mode selects the VU0 stack for the current matrix (vf28..vf31). */
    switch (gPglContext.matrixMode) {
    case PGL_MODELVIEW:
        vu0PushModelviewMatrix();
        break;
    case PGL_PROJECTION:
        vu0PushProjectionMatrix();
        break;
    case PGL_TEXTURE_MATRIX:
        vu0PushTextureMatrix();
        break;
    }
}

void pglPopMatrix(void)
{
    struct PglContext *ctx = &gPglContext;

    if (0) {
        printf("%s: Modelview stack underflow.\n", "pglPopMatrix");
        printf("%s: Projection stack underflow.\n", "pglPopMatrix");
        printf("%s: Texture stack underflow.\n", "pglPopMatrix");
    }
    /* The mode selects the VU0 stack for the current matrix (vf28..vf31). */
    switch (ctx->matrixMode) {
    case PGL_MODELVIEW:
        vu0PopModelviewMatrix();
        break;
    case PGL_PROJECTION:
        vu0PopProjectionMatrix();
        break;
    case PGL_TEXTURE_MATRIX:
        vu0PopTextureMatrix();
        break;
    }
    ctx->matrixChanged = 1;
}

void pglScaledFrustum(float left, float right, float bottom, float top, float zNear, float zFar,
                      float scale)
{
    struct PglContext *ctx = &gPglContext;
    float m[16];

    m[0] = 2.0f * scale / (right - left);
    m[1] = 0.0f;
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[5] = 2.0f * scale / (top - bottom);
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = (right + left) / (right - left);
    m[9] = (top + bottom) / (top - bottom);
    m[10] = -(zFar + zNear) / (zFar - zNear);
    m[11] = -1.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = -2.0f * zFar * zNear / (zFar - zNear);
    m[15] = 0.0f;

    pgluMultMatrix(m);
    ctx->nearPlane = zNear;
    ctx->farPlane = zFar;
}

void pglOrtho(float left, float right, float bottom, float top, float zNear, float zFar)
{
    struct PglContext *ctx = &gPglContext;
    float m[16];

    m[0] = 2.0f / (right - left);
    m[1] = 0.0f;
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[5] = 2.0f / (top - bottom);
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
    /* This projection puts the depth scale in element 11, not 10. */
    m[10] = 0.0f;
    m[11] = -2.0f / (zFar - zNear);
    m[12] = (left + right) / (left - right);
    m[13] = (bottom + top) / (bottom - top);
    m[14] = (zNear + zFar) / (zNear - zFar);
    m[15] = 1.0f;

    pgluMultMatrix(m);
    ctx->nearPlane = zNear;
    ctx->farPlane = zFar;
}
