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
    red = ({
        float value = r * 255.0f, converted;
        int result;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(result) : "f"(value));
        result;
    });
    green = ({
        float value = g * 255.0f, converted;
        int result;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(result) : "f"(value));
        result;
    });
    blue = ({
        float value = b * 255.0f, converted;
        int result;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(result) : "f"(value));
        result;
    });
    alpha = ({
        float value = a * 255.0f, converted;
        int result;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(result) : "f"(value));
        result;
    });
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
#define STORE_VECTOR(dst) EE_VU0_STORE_VF2_MEM(dst)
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

extern void abort(void);

void pglAssertFailed(const char *expression, const char *file, int line)
{
    printf("%s(%d): %s, assertion failed.\n", file, line, expression);
    abort();
}
