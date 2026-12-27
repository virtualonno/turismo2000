#include "c_library.h"
#include "ee_vu0.h"
#include "pgl_context.h"

unsigned int pglPackColor(float r, float g, float b, float a)
{
    unsigned int red, green, blue, alpha;

    r = clampFloat(r, 1.0f, 0.0f);
    g = clampFloat(g, 1.0f, 0.0f);
    b = clampFloat(b, 1.0f, 0.0f);
    a = clampFloat(a, 1.0f, 0.0f);
    red = eeFloatToInt(r * 255.0f);
    green = eeFloatToInt(g * 255.0f);
    blue = eeFloatToInt(b * 255.0f);
    alpha = eeFloatToInt(a * 255.0f);
    return (alpha << 24) | (blue << 16) | (green << 8) | red;
}

void pglSetLightScalar(struct PglContext *ctx, struct PglLight *light, unsigned int property,
                       float value)
{
    float limited;
    switch (property) {
    case PGL_SPOT_EXPONENT:
        limited = clampFloat(value, 128.0f, 0.0f);
        light->spotTable = 0;
        light->spotExponent = limited;
        light->encodedExponent = pglEncodeLightExponent(limited);
        break;
    case PGL_SPOT_CUTOFF:
        light->cutoff = value;
        if (value != 180.0f)
            light->cosCutoff = pgluCosDegrees(value);
        break;
    case PGL_CONSTANT_ATTENUATION:
        light->constant = value;
        break;
    case PGL_LINEAR_ATTENUATION:
        light->linear = value;
        break;
    case PGL_QUADRATIC_ATTENUATION:
        light->quadratic = value;
        break;
    }
}

/* Positions and directions are kept in eye space; those with w = 0 are brought to length 1. */
void pglSetLightVector(struct PglContext *ctx, struct PglLight *light, unsigned int property,
                       u_long128 value)
{
    union {
        u_long128 vector;
        float component[4];
    } v;

#define LOAD_VECTOR() EE_VU0_LOAD_VF2_NI(v.vector)
#define TRANSFORM() vu0TransformVf2ByCurMatrix()
#define NORMALIZE() vu0NormalizeLightVector()
#define STORE_VECTOR(destination) EE_VU0_STORE_VF2_MEM(destination)
    v.vector = value;
    switch (property) {
    case PGL_AMBIENT:
        *(u_long128 *)light->ambient = v.vector;
        break;
    case PGL_DIFFUSE:
        *(u_long128 *)light->diffuse = v.vector;
        break;
    case PGL_SPECULAR:
        *(u_long128 *)light->specular = v.vector;
        break;
    case PGL_POSITION:
        LOAD_VECTOR();
        if (v.component[3] == 0.0f)
            NORMALIZE();
        TRANSFORM();
        STORE_VECTOR(light->position);
        break;
    case PGL_SPOT_DIRECTION:
        LOAD_VECTOR();
        TRANSFORM();
        NORMALIZE();
        STORE_VECTOR(light->direction);
        break;
    }
#undef LOAD_VECTOR
#undef TRANSFORM
#undef NORMALIZE
#undef STORE_VECTOR
    if (light->enabled)
        ctx->lightState |= PGL_LIGHT_LIST_CHANGED;
}

void pglAssertFailed(const char *expression, const char *file, int line)
{
    printf("%s(%d): %s, assertion failed.\n", file, line, expression);
    abort();
}
