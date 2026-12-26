#include "ee_mmi.h"
#include "ee_vu0.h"
#include "pgl_context.h"

/* Whether a colour has red, green or blue; it looks at the bits, so -0.0f counts. */
#define PGL_HAS_COLOR(color) \
    ((((int *)(color))[0] | ((int *)(color))[1] | ((int *)(color))[2]) != 0)

void pglScanMask(int mode)
{
    struct PglContext *ctx = &gPglContext;

    switch (mode) {
    case PGL_FIELD_NONE:
        ctx->scanmsk.mask = 0;
        ctx->dirty |= PGL_DIRTY_SCANMSK;
        break;
    case PGL_FIELD_EVEN:
        ctx->scanmsk.mask = 2;
        ctx->dirty |= PGL_DIRTY_SCANMSK;
        break;
    case PGL_FIELD_ODD:
        ctx->scanmsk.mask = 3;
        ctx->dirty |= PGL_DIRTY_SCANMSK;
        break;
    case PGL_FIELD_CURRENT:
        ctx->scanmsk.mask = (unsigned char)ctx->field | 2;
        ctx->dirty |= PGL_DIRTY_SCANMSK;
        break;
    case PGL_FIELD_OTHER:
        ctx->scanmsk.mask = (unsigned char)ctx->field ^ 3;
        ctx->dirty |= PGL_DIRTY_SCANMSK;
        break;
    default:
        PGL_ERROR("pglScanMask", "Invalid enumerate");
        break;
    }
}

void pglUpdateLightList(struct PglContext *ctx)
{
    struct PglLight *light;
    int i, count = 0;
    *(u_long128 *)ctx->eyeLightDirections[0] = 0;
    *(u_long128 *)ctx->eyeLightDirections[1] = 0;
    *(u_long128 *)ctx->eyeLightDirections[2] = 0;
    ctx->enabledLights = 0;
    ctx->extraLights = 0;
    ctx->lightState = (ctx->lightState | PGL_LIGHT_CHANGES) &
                      ~(PGL_LIGHT_LIST_CHANGED | PGL_SPECULAR_LIGHTS | PGL_POSITIONAL_LIGHTS);
    vu0Nop();
    vu0LoadVf1(ctx->globalAmbient);
    for (i = 0, light = ctx->lights; i < 8; ++i, ++light) {
        unsigned char diffuse, specular, directional;
        struct PglLight *previous;
        light->slot = -1;
        if (!light->enabled)
            continue;
        previous = ctx->enabledLights;
        ctx->enabledLights = light;
        light->next = previous;
        vu0LoadVf2(light->ambient);
        diffuse = PGL_HAS_COLOR(light->diffuse);
        specular = PGL_HAS_COLOR(light->specular);
        directional = (light->position[3] == 0.0f) ? 1 : 0;
        vu0AddVf1Vf2();
        if (!directional && (diffuse || specular))
            ctx->lightState |= PGL_POSITIONAL_LIGHTS;
        if (specular)
            ctx->lightState |= PGL_SPECULAR_LIGHTS;
        if (count < 4) {
            if (diffuse && directional) {
                light->slot = count;
                ctx->eyeLightDirections[0][count] = light->position[0];
                ctx->eyeLightDirections[1][count] = light->position[1];
                ctx->eyeLightDirections[2][count] = light->position[2];
                *(u_long128 *)ctx->lightDiffuse[count] = *(u_long128 *)light->diffuse;
                ++count;
            }
            if (!specular && (!diffuse || directional))
                continue;
        } else if (!diffuse && !specular)
            continue;
        previous = ctx->extraLights;
        ctx->extraLights = light;
        light->nextExtra = previous;
    }
    vu0StoreVf1(ctx->lightAmbient);
}

/* One vector in vf2: from and to memory, through the matrix in vf20 to vf23, and to the
   length of one. */
#define LOAD_VF2(vector) EE_VU0_LOAD_VF2(vector)
#define STORE_VF2(vector) EE_VU0_STORE_VF2(vector)
#define TRANSFORM_VF2() EE_VU0_TRANSFORM_VF2()
#define NORMALIZE_VF2() EE_VU0_NORMALIZE_VF2()

void pglUpdateLightVectors(struct PglContext *ctx)
{
    struct PglLight *light;
    u_long128 x, y, z, lo, hi, zero;

    ctx->lightState &= ~PGL_LIGHT_VECTORS_CHANGED;
    PGL_LOAD_MODELVIEW(ctx);
    zero = 0;
    *(u_long128 *)ctx->modelLightDirections[0] = zero;
    *(u_long128 *)ctx->modelLightDirections[1] = zero;
    *(u_long128 *)ctx->modelLightDirections[2] = zero;
    /* Transpose the rotation and apply it to the negated translation. */
    EE_VU0_TRANSPOSE_20_22_IN_PLACE(x, hi, z, lo, y);
    vu0InitViewDirection();
    if (ctx->normalize)
        NORMALIZE_VF2();
    STORE_VF2(ctx->viewDirection);
    for (light = ctx->enabledLights; light; light = light->next) {
        int slot;
        LOAD_VF2(light->position);
        TRANSFORM_VF2();
        if (light->position[3] == 0.0f && ctx->normalize)
            NORMALIZE_VF2();
        STORE_VF2(light->modelPosition);
        LOAD_VF2(light->direction);
        TRANSFORM_VF2();
        if (ctx->normalize)
            NORMALIZE_VF2();
        STORE_VF2(light->modelDirection);
        slot = light->slot;
        if (slot >= 0) {
            /* The first read observes VU0's sqc2 before the column is copied. */
            const volatile float *first = light->modelPosition;
            ctx->modelLightDirections[0][slot] = *first;
            ctx->modelLightDirections[1][slot] = light->modelPosition[1];
            ctx->modelLightDirections[2][slot] = light->modelPosition[2];
        }
    }
}

void pglUpdateLightColors(struct PglContext *ctx)
{
    struct PglLight *light;

    ctx->lightState &= ~PGL_LIGHT_COLORS_CHANGED;
    vu0Nop();
    vu0LoadVf1(ctx->material[0].emission);
    vu0LoadVf2(ctx->material[0].ambient);
    vu0LoadVf3(ctx->material[0].diffuse);
    vu0LoadVf4(ctx->material[0].specular);
    if (PGL_HAS_COLOR(ctx->material[0].specular))
        ctx->lightState |= PGL_SPECULAR_MATERIAL;
    else
        ctx->lightState &= ~(PGL_SPECULAR_MATERIAL | PGL_LIGHT_COLORS_CHANGED);
    for (light = ctx->extraLights; light; light = light->nextExtra) {
        EE_VU0_MULTIPLY_EXTRA_LIGHT(light->diffuse, light->specular,
                                    light->materialDiffuse, light->materialSpecular);
    }
    EE_VU0_COMBINE_LIT_COLORS(ctx->lightAmbient,
                              ctx->lightDiffuse[0], ctx->lightDiffuse[1],
                              ctx->lightDiffuse[2], ctx->lightDiffuse[3],
                              ctx->litAmbient,
                              ctx->litDiffuse[0], ctx->litDiffuse[1],
                              ctx->litDiffuse[2], ctx->litDiffuse[3]);
}

struct PglConstantColorPacket {
    struct PglDmaTag tag;
    u_long128 row;
    unsigned int stmask;
    unsigned int mask;
    unsigned int unpack;
    unsigned int stcycl;
};

void pglSendConstantColor(struct PglContext *ctx, int count, int textured)
{
    struct PglConstantColorPacket *packet = (struct PglConstantColorPacket *)ctx->packet;
    unsigned int color = (unsigned char)textured ? ctx->texturedColor : ctx->color;
    u_long128 expanded;

    packet->tag.command = PGL_DMA_CNT | 2;
    packet->tag.address = 0;
    packet->tag.vif0 = PGL_VIF_STCYCL | 0x400;
    packet->tag.vif1 = PGL_VIF_STROW;
    expanded = eeExtendLowBytesFromZero(color);
    expanded = eeExtendLowHalfsFromZero(expanded);
    packet->row = expanded;
    packet->stmask = PGL_VIF_STMASK;
    packet->mask = PGL_MASK_ROW;
    packet->unpack = PGL_UNPACK_4_WORDS_MASKED | PGL_VU_COLORS | ((unsigned int)count << 16);
    packet->stcycl = PGL_VIF_STCYCL | 0x404;
    ctx->packet = (struct PglPacket *)(packet + 1);
    ctx->vifMask = PGL_MASK_ROW;
}

unsigned int *pglGenerateColors(struct PglContext *ctx, const float *vertices, const float *normals,
                                const unsigned int *colors, int count)
{
    u_long128 *output;

    output = (u_long128 *)(ctx->packetEnd -= (count + 3) >> 2);
    ctx->colorCallback((float *)output, vertices, normals, (const float *)colors, count);
    return (unsigned int *)output;
}

float *pglGenerateTexCoords(struct PglContext *ctx, const float *vertices, const float *normals,
                            const float *texcoords, int count)
{
    u_long128 *output;

    output = (u_long128 *)(ctx->packetEnd -= (count + 1) >> 1);
    ctx->texcoordCallback(0, 0, 0, 0, 0);
    ctx->texcoordCallback((float *)output, vertices, normals, texcoords, count);
    return (float *)output;
}
