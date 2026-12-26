#include "ee_vu0.h"
#include "pgl_context.h"

static float gEnvironmentMatrix[16] __attribute__((aligned(16)));

void pglLightModelfv(unsigned int name, const float *params)
{
    struct PglContext *ctx = &gPglContext;

    switch (name) {
    case PGL_LIGHT_MODEL_AMBIENT:
        ctx->globalAmbient[0] = params[0];
        ctx->globalAmbient[1] = params[1];
        ctx->globalAmbient[2] = params[2];
        ctx->globalAmbient[3] = params[3];
        break;
    case PGL_LIGHT_MODEL_LOCAL_VIEWER:
        if (params[0] != 0.0f)
            ctx->lightState |= PGL_LOCAL_VIEWER;
        else
            ctx->lightState &= ~PGL_LOCAL_VIEWER;
        break;
    case PGL_LIGHT_MODEL_TWO_SIDE:
        printf("%s: Sorry, two side light not supported.\n", "pglLightModelfv");
        break;
    default:
        /* The loop in the macro keeps this printf a call. The one above became a jump. */
        PGL_ERROR("pglLightModelfv", "Invalid enumerate");
        break;
    }
}

int pglEncodeLightExponent(float value)
{
    float step = 64.0f;
    int fixed = 0, highest = 0;
    int i, fraction, reversed;

    for (i = 10; i >= 0; --i) {
        fixed <<= 1;
        if (value >= step) {
            value -= step;
            fixed |= 1;
            if (highest < i)
                highest = i;
        }
        step *= 0.5f;
    }

    /* The fractional nibble is stored in reverse bit order. */
    fraction = fixed & 15;
    fixed >>= 4;
    reversed = 0;
    for (i = 0; i < 4; ++i) {
        reversed <<= 1;
        reversed |= (fraction >> i) & 1;
    }
    fixed |= reversed << 6;
    return fixed | (highest << 16);
}

float pglPowEncoded(int exponent, float base)
{
    float result = 1.0f;
    float power = base;
    float root = base;
    int highest, i;

    root = squareRoot(root);
    highest = exponent >> 16;
    for (i = highest - 4; i >= 0; --i) {
        if (exponent & 1)
            result *= power;
        power *= power;
        exponent >>= 1;
    }
    /* The fractional bits are reversed by pglEncodeLightExponent. */
    exponent >>= 9 - highest;
    for (i = 4; i >= 0; --i) {
        if (exponent & 1)
            result *= root;
        exponent >>= 1;
        root = squareRoot(root);
    }
    return result;
}

float pgluSinDegrees(float angle)
{
    pgluSinCosDegrees(angle);
    return vu0ReadVf1XInterlocked();
}

float pgluCosDegrees(float angle)
{
    pgluSinCosDegrees(angle);
    return vu0ReadVf1YInterlocked();
}

void pgluReflectionTexCoords(float *out, const float *vertices, const float *normals,
                             const float *texcoords, int count)
{
    struct PglContext *ctx = &gPglContext;
    u_long128 x, y, z, lo, hi, upper;

    if (count) {
        pgluTransformReflectionTexCoords(out, vertices, normals, texcoords, count);
        return;
    }
    PGL_LOAD_MODELVIEW(ctx);
    /* Transpose the rotation and apply it to the negated translation. */
    EE_VU0_INVERT_MODELVIEW_FOR_REFLECTION(x, y, z, lo, hi, upper);
}

void pgluEnvironmentTexCoords(float *out, const float *vertices, const float *normals,
                              const float *texcoords, int count)
{
    struct PglContext *ctx = &gPglContext;
    unsigned char saved;
    u_long128 x, y, z, lo, hi;

    if (count) {
        pgluTransformReflectionTexCoords(out, vertices, normals, texcoords, count);
        return;
    }
    if (out) {
        pglPushMatrix();
        pgluInvertRigidMatrix();
        pgluStoreMatrix(gEnvironmentMatrix);
        pglPopMatrix();
        return;
    }

    saved = ctx->matrixChanged;
    PGL_LOAD_MODELVIEW(ctx);
    pglPushMatrix();
    pgluLoadMatrix(gEnvironmentMatrix);

    /* Compose with the saved matrix. */
    vu0ComposeCurWith20To23();

    /* Transpose the rotation and apply it to the negated translation. */
    EE_VU0_TRANSPOSE_20_22_IN_PLACE(x, hi, z, lo, y);

    /* Change basis for texture coordinate generation. */
    vu0ApplyEnvTexCoordBasis();
    pglPopMatrix();
    ctx->matrixChanged = saved;
}
