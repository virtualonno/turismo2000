#include "c_library.h"
#include "ee_cpu.h"
#include "ee_hw_regs.h"
#include "ee_vu0.h"
#include "ee_kernel_calls.h"
#include "pgl_context.h"
#include "pgl_format.h"

static unsigned char gPglInitialized = 0;
struct PglContext gPglContext __attribute__((aligned(64)));
struct PglDisplayState gPglDisplay;

struct TexFile *pgluRemapTextures(struct TexFile *file, unsigned int address)
{
    int delta, i;
    struct TexImage *image;

    if (file->magic != TEX_FILE_MAGIC) {
        printf("%s: Bad magic.\n", "pgluRemapTextures");
        return 0;
    }

    address >>= 6;
    delta = address - file->block;
    file->block = address;

    for (i = 0; i < file->count; i++) {
        file->textures[i].tbp += delta;
        file->textures[i].cbp += delta;
    }
    /* Image links are byte offsets; the zero-next record terminates the image chain. */
    if (file->images) {
        image = file->images;
        while (image->next) {
            image->base += delta;
            image = (struct TexImage *)((char *)image + image->next);
        }
    }
    return file;
}

void pgluAppendTextureUpload(struct TexImage *image)
{
    struct PglContext *ctx = &gPglContext;

    while (image->next) {
        struct PglPacket *packet = ctx->packet;
        int qwc;

        ctx->packet += 7;
        PGL_DIRECT_TAG(packet, 6);
        ((struct PglDmaTag *)packet)->vif0 = PGL_VIF_FLUSH;
        qwc = __pglSetWritePixelsPacket(packet + 1, (const union PglTransferBuffer *)&image->base,
                                        0, 0, image->w, image->h);
        PGL_APPEND_IMAGE(ctx, qwc, image + 1);
        image = (struct TexImage *)((char *)image + image->next);
    }
}

void pgluUploadTextures(struct TexImage *image)
{
    unsigned long packet[12];
    while (image->next) {
        int qwc = __pglSetWritePixelsPacket((struct PglPacket *)packet,
                                            (const union PglTransferBuffer *)&image->base,
                                            0, 0, image->w, image->h);
        FlushCache(0);
        pglSendDmaBlock(PGL_CHANNEL_GIF, packet, 6);
        pglSendDmaBlock(PGL_CHANNEL_GIF, (const unsigned long *)(image + 1), qwc);
        image = (struct TexImage *)((char *)image + image->next);
    }
    __pglDMASync(PGL_CHANNEL_GIF);
}

void pgluSetMaterialCallback(void (*callback)(int id))
{
    gPglContext.materialCallback = callback;
}

void pgluSelectFont(struct PgluFont *font, const unsigned long *texture)
{
    struct PgluState *state = &gPgluState;

    state->fontTex0 = texture[0];
    state->fontTex1 = texture[1];
    state->font = font;
    state->previousChar = -1;
}

void pgluTextPosition(int x, int y)
{
    struct PglContext *ctx = &gPglContext;
    struct PgluState *state = &gPgluState;
    int shift = ctx->fieldEnabled ? 3 : 4;
    int left = ctx->viewportX, top = ctx->viewportY;

    state->lineStart.xy.x = ctx->frame.start.xy.x + (left << 4) + (x << 4);
    state->lineStart.xy.y = ctx->frame.start.xy.y + (top << 4) + (y << shift);
    state->pen = state->lineStart;
}

void pgluPrintf(const char *format, ...)
{
    va_list args;
    int open = (int)gPgluState.textEnd;
    va_start(args, format);
    if (!open)
        pgluBeginText();
    if (__format_output(pgluPutChar, format, args) == -1)
        printf("__format_output error.\n");
    if (!open)
        pgluEndText();
    va_end(args);
}

void pgluNormalize3(float *v, float x, float y, float z)
{
    float scale = inverseSquareRoot(x * x + y * y + z * z);
    v[0] = x * scale;
    v[1] = y * scale;
    v[2] = z * scale;
}

void pgluCross3(float *out, const float *a, const float *b)
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

void pgluLookAt(float eyeX, float eyeY, float eyeZ, float centerX, float centerY, float centerZ,
                float upX, float upY, float upZ)
{
    float matrix[16] __attribute__((aligned(16)));
    float forward[4], upDirection[4], up[4], right[4];

    pgluNormalize3(forward, centerX - eyeX, centerY - eyeY, centerZ - eyeZ);
    pgluNormalize3(upDirection, upX, upY, upZ);
    pgluCross3(right, forward, upDirection);
    pgluCross3(up, right, forward);

    matrix[0] = right[0];
    matrix[4] = right[1];
    matrix[8] = right[2];
    matrix[1] = up[0];
    matrix[5] = up[1];
    matrix[9] = up[2];
    matrix[2] = -forward[0];
    matrix[6] = -forward[1];
    matrix[10] = -forward[2];
    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = 0.0f;
    matrix[3] = 0.0f;
    matrix[7] = 0.0f;
    matrix[11] = 0.0f;
    matrix[15] = 1.0f;
    pgluMultMatrix(matrix);
    pgluTranslate(-eyeX, -eyeY, -eyeZ);
}

void pgluOffsetClipPlanes(float offset)
{
    struct PglContext *ctx = &gPglContext;
    float matrix[16];
    float farPlane = ctx->farPlane + offset;
    float nearPlane = ctx->nearPlane + offset;
    int mode = ctx->matrixMode;

    pglMatrixMode(PGL_PROJECTION);
    pgluStoreMatrix(matrix);
    matrix[10] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    matrix[14] = -2.0f * farPlane * nearPlane / (farPlane - nearPlane);
    pgluLoadMatrix(matrix);
    pglMatrixMode(mode);
    ctx->matrixChanged = 1;
}

void pgluCallTstrip(struct PgluTstripList *list)
{
    struct PglContext *ctx = &gPglContext;

    PGL_CHECK_ALIGNMENT(list, "pgluCallTstrip");
    if (ctx->path)
        PGL_ERROR("pgluCallTstrip", "Not supported path");
    pgluDrawTstripList(list, ctx->program);
}

void pgluUploadStripLighting(struct PglContext *ctx, unsigned int *strip)
{
    if (strip[2] & (PGL_PRIM_TEXTURE << 15))    /* the PRIM register in the GIF tag */
        ctx->colorScale = 128.0f;
    else
        ctx->colorScale = 255.0f;
    pgluUploadLighting(ctx);
}

void pgluUploadReflection(struct PglContext *ctx)
{
    struct PglDmaTag *tag = (struct PglDmaTag *)ctx->packet;

    tag->command = PGL_DMA_CNT | 4;
    tag->address = 0;
    tag->vif0 = PGL_VIF_NOP;
    tag->vif1 = PGL_UNPACK_4_WORDS | PGL_VU_LIGHTING | (4 << 16);
    EE_VU0_STORE_MATRIX_20_23(tag + 1);
    ctx->packet = (struct PglPacket *)(tag + 5);
}

/* The GIF tag starts one word into the strip, not at a doubleword boundary. */
struct StripHead {
    int unpack;
    unsigned long tagLow __attribute__((packed));
    int tagHigh;
};

#define PGL_STRIP_TAG_LOW(destination, src) \
    do { \
        const struct StripHead *strip = (src); \
        (destination) = strip->tagLow; \
    } while (0)

/* Calls a strip whose GIF tag takes the bits of primKept from the context: the changed tag
   goes to the VU behind the strip's own. */
void pgluCallMaskedStrip(struct PglContext *ctx, unsigned int *data, int count, int pending)
{
    struct MaskedStripPacket {
        struct PglDmaTag refTag;
        struct PglDmaTag cntTag;
        struct PglPacket stripTag;
    };
    const struct StripHead *head = (const struct StripHead *)data;
    struct PgluState *state = &gPgluState;
    struct MaskedStripPacket *tag = (struct MaskedStripPacket *)ctx->packet;
    unsigned long low, high;
    unsigned int prim;

    tag->refTag.command = PGL_DMA_REF | (count - 1);
    tag->refTag.address = (unsigned int)(data + 1);
    tag->refTag.vif0 = pending ? PGL_VIF_MSCAL | pending : PGL_VIF_NOP;
    tag->refTag.vif1 = PGL_VIF_NOP;
    tag->cntTag.command = PGL_DMA_CNT | 1;
    tag->cntTag.address = 0;
    tag->cntTag.vif0 = PGL_VIF_NOP;
    tag->cntTag.vif1 = PGL_UNPACK_4_WORDS | PGL_VU_STRIP_TAG | (1 << 16);
    PGL_STRIP_TAG_LOW(low, head);
    high = head->tagHigh;
    low &= ~((unsigned long)state->primKept << 47);
    prim = state->primKept;
    prim &= ctx->prim;
    low |= (unsigned long)prim << 47;
    tag->stripTag.data = low;
    tag->stripTag.reg = high;
    ctx->packet = (struct PglPacket *)(tag + 1);
}

void pgluDrawTstripList(struct PgluTstripList *list, int program)
{
    struct PglContext *ctx = &gPglContext;
    int i, start, pending;
    int lighting, texcoords, limit;
    struct PglDmaTag *tag;

    if (!program)
        return;
    if (ctx->vifMask != PGL_MASK_KEEP_W)
        pglSetVertexMask(ctx, PGL_MASK_KEEP_W);
    if (ctx->matrixChanged)
        pgluUpdateMatrix(ctx);
    start = pending = 0;
    ctx->vertexCount += list->vertices;
    ctx->primitiveCount += list->primitives;
    lighting = list->flags & 1;
    texcoords = list->flags & 2;
    if (texcoords) {
        program += PGL_VU_WITH_SHADING;
        start = PGL_VU_SHADE_REFLECTION;
        if (ctx->texcoordCallback)
            ctx->texcoordCallback(0, 0, 0, 0, 0);
        else
            pgluReflectionTexCoords(0, 0, 0, 0, 0);
        lighting = 0;
    }
    if (lighting) {
        program += PGL_VU_WITH_SHADING;
        if (ctx->shadingMode == PGL_SHADE_SPECULAR) {
            start = PGL_VU_SHADE_HIGHLIGHT;
            pgluReflectionTexCoords(0, 0, 0, 0, 0);
        } else {
            start = PGL_VU_SHADE_LIGHTS;
        }
    }

    /* Each reference packet starts the previous strip; flush the last below. */
    limit = 2;
    for (i = 0; i < list->count; ++i) {
        if (list->strips[i].material && ctx->materialCallback)
            ctx->materialCallback(list->strips[i].material);
        if (gPgluState.primOverride) {
            pgluCallMaskedStrip(ctx, list->strips[i].data, list->strips[i].size, pending);
        } else {
            int size = list->strips[i].size;
            unsigned int *src = list->strips[i].data;
            tag = (struct PglDmaTag *)ctx->packet;
            tag->command = PGL_DMA_REF | size;
            tag->address = (unsigned int)src;
            tag->vif0 = PGL_VIF_ITOP | start;
            tag->vif1 = pending ? PGL_VIF_MSCAL | pending : PGL_VIF_NOP;
            ctx->packet = (struct PglPacket *)(tag + 1);
        }
        if (texcoords && i < 2)
            pgluUploadReflection(ctx);
        if (lighting) {
            if (ctx->lightState & PGL_LIGHT_CHANGES)
                limit = i + 2;
            if (i < limit)
                pgluUploadStripLighting(ctx, list->strips[i].data);
        }
        pending = program;
        if (!ctx->transformSent) {
            pgluUploadTransform(ctx, PGL_VU_TRANSFORM);
            pending -= PGL_VU_WITH_TRANSFORM;
            ctx->transformSent = 1;
        }
        if (ctx->dirty & ~PGL_DIRTY_CONTEXT_2) {
            __pglUnpackFlush(ctx, PGL_VU_REGISTERS);
            pending -= PGL_VU_WITH_REGISTERS;
        }
    }
    if (pending) {
        tag = (struct PglDmaTag *)ctx->packet;
        tag->command = PGL_DMA_CNT;
        tag->address = 0;
        tag->vif0 = PGL_VIF_ITOP | start;
        tag->vif1 = PGL_VIF_MSCAL | pending;
        ctx->packet = (struct PglPacket *)(tag + 1);
    }
}

/* Registers that text sets for itself and that go back afterwards. */
#define PGL_DIRTY_TEXT \
    (PGL_DIRTY_ALPHA | PGL_DIRTY_TEST | PGL_DIRTY_CLAMP | PGL_DIRTY_TEX1 | PGL_DIRTY_TEX0)

void pgluBeginText(void)
{
    struct PgluState *state = &gPgluState;
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet, *cursor;
    unsigned long mask;
    unsigned long test, tex0, tex1, clamp, alpha;
    unsigned long prim = (unsigned short)(ctx->prim | PGL_PRIM_SPRITE | PGL_PRIM_TEXTURE |
                                          PGL_PRIM_BLEND | PGL_PRIM_TEXELS);

    if (!ctx->path) {
        test = GS_REG_TEST;
        tex0 = GS_REG_TEX0;
        tex1 = GS_REG_TEX1;
        clamp = GS_REG_CLAMP;
        alpha = GS_REG_ALPHA;
        mask = PGL_DIRTY_TEXT & PGL_DIRTY_CONTEXT_1;
    } else {
        test = GS_REG_TEST + 1;
        tex0 = GS_REG_TEX0 + 1;
        tex1 = GS_REG_TEX1 + 1;
        clamp = GS_REG_CLAMP + 1;
        alpha = GS_REG_ALPHA + 1;
        mask = PGL_DIRTY_TEXT & PGL_DIRTY_CONTEXT_2;
    }
    ctx->dirty &= ~mask;
    pgluFlushRegisters();

    packet = ctx->packet;
    state->textStart = packet + 1;
    cursor = packet + 2;
    /* The original writes the scan mask here, not the test it holds back above. */
    PGL_PUT(cursor, test, PGL_REGISTER(ctx->scanmsk) & ~1UL);
    PGL_PUT_WORDS(cursor, alpha, PGL_BLEND_ALPHA, 0);
    PGL_PUT(cursor, tex1, state->fontTex1);
    PGL_PUT(cursor, tex0, state->fontTex0);
    PGL_PUT(cursor, clamp, 0);
    PGL_PUT_WORDS(cursor, GS_REG_RGBAQ, ctx->texturedColor, PGL_Q_ONE);
    PGL_PUT(cursor, GS_REG_PRIM, prim);
    state->textEnd = cursor;

    state->previousChar = -1;
    ctx->dirty |= mask;
}

void pgluEndText(void)
{
    struct PglContext *ctx = &gPglContext;
    struct PgluState *state = &gPgluState;
    int count;
    struct PglPacket *packet;

    if (state->textStart) {
        packet = ctx->packet;
        count = ((unsigned int)state->textEnd - (unsigned int)state->textStart) >> 4;
        if (count) {
            PGL_DIRECT_TAG(packet, count);
            ctx->packet += 1 + count;
        }
        PGL_SET(packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG(count - 1));
        state->textStart = 0;
        state->textEnd = 0;
    }
}

int pgluPutChar(int c)
{
    struct PglContext *ctx = &gPglContext;
    struct PgluState *state = &gPgluState;
    struct PgluFont *font = state->font;
    struct PgluGlyph *g = (struct PgluGlyph *)((unsigned int)font + c * sizeof(struct PgluGlyph));
    int shift = ctx->fieldEnabled ? 3 : 4;
    struct PglPacket *cursor;

    if (!font)
        return -1;
    switch (c) {
    case '\n':
        state->pen.xy.x = state->lineStart.xy.x;
        state->pen.xy.y += (font->height + state->lineSpacing) << shift;
        state->previousChar = -1;
        break;
    case '\r':
        state->pen.xy.x = state->lineStart.xy.x;
        state->previousChar = -1;
        break;
    default:
        if (state->previousChar >= 0) {
            struct PgluGlyph *previous = &font->glyphs[state->previousChar];
            int bit = (previous->right * font->columns + g->left) * font->bits;
            int i = bit >> 3;
            int pair = font->kerning[i] | (font->kerning[i + 1] << 8);
            pair = (pair >> (bit & 7)) & ((1 << font->bits) - 1);
            state->pen.xy.x -= pair << 4;
        }

        cursor = state->textEnd;
        if (state->textEnd) {
            unsigned long xy, xy2, uv, uv2;

            xy = state->pen.word;
            xy -= g->y << (16 + shift);
            xy += g->x << 4;
            xy2 = xy + ((g->h << (16 + shift)) | (g->w << 4));
            uv = (((g->v << 4) + 8) << 16) | ((g->u << 4) + 8);
            uv2 = uv + ((g->h << 20) | (g->w << 4));

            PGL_PUT(cursor, GS_REG_UV, uv);
            PGL_PUT_WORDS(cursor, GS_REG_XYZ3, xy, ctx->vertexDepth);
            PGL_PUT(cursor, GS_REG_UV, uv2);
            PGL_PUT_WORDS(cursor, GS_REG_XYZ2, xy2, ctx->vertexDepth);
            state->pen.xy.x += (state->letterSpacing + g->advance) << 4;
            state->previousChar = c;
            state->textEnd = cursor;
        }
    }
    return 0;
}

void pgluUpdateMatrix(struct PglContext *ctx)
{
    /* The current matrix is in vf28..vf31. Leave the product in vf24..vf27. */
    vu0Nop();
    switch (ctx->matrixMode) {
    case PGL_MODELVIEW:
        vu0LoadProjectionTo24(PGL_VU0_PROJECTION);
        vu0Multiply24By28();
        break;
    case PGL_PROJECTION:
        vu0Move28To24();
        vu0LoadModelviewTo1(PGL_VU0_MODELVIEW);
        vu0Multiply24By1();
        break;
    case PGL_TEXTURE_MATRIX:
        vu0LoadProjectionTo24(PGL_VU0_PROJECTION);
        vu0LoadModelviewTo1(PGL_VU0_MODELVIEW);
        vu0Multiply24By1();
        break;
    }
    ctx->matrixChanged = 0;
    ctx->transformSent = 0;
    ctx->lightState |= PGL_LIGHT_VECTORS_CHANGED;
}

void pgluUploadTransform(struct PglContext *ctx, int address)
{
    unsigned int *packet = (unsigned int *)ctx->packet;
    struct PglDmaTag *tag = (struct PglDmaTag *)ctx->packet;

    /* The four columns of the product, then the four vectors for the picture. */
    tag->vif1 = PGL_UNPACK_4_WORDS | (8 << 16) | address;
    tag->command = PGL_DMA_CNT | 8;
    tag->address = 0;
    tag->vif0 = PGL_VIF_NOP;
    vu0Nop();
    EE_VU0_STORE_MATRIX_24_27(packet + 4);
    vu0StoreSlotViaVf1(PGL_VU0_SCALE, packet + 20 + 4 * PGL_VU0_SCALE);
    vu0StoreSlotViaVf1(PGL_VU0_OFFSET, packet + 20 + 4 * PGL_VU0_OFFSET);
    vu0StoreSlotViaVf1(PGL_VU0_LIMITS, packet + 20 + 4 * PGL_VU0_LIMITS);
    vu0StoreSlotViaVf1(PGL_VU0_CLIP_SCALE, packet + 20 + 4 * PGL_VU0_CLIP_SCALE);
    if (ctx->exactClipping) {
        float *values = (float *)packet;
        values[32] = 1.0f;
        values[33] = 1.0f;
        values[34] = 1.0f;
        values[35] = 1.0f;
    }
    ctx->packet = (struct PglPacket *)(packet + 36);
}

void pgluFlushRegisters(void)
{
    struct PglContext *ctx = &gPglContext;
    unsigned int *packet = (unsigned int *)ctx->packet;
    int count = pglPackDirtyRegisters(ctx, packet + 8);
    int size = count + 1;
    struct PglDmaTag *tag = (struct PglDmaTag *)packet;

    tag->command = PGL_DMA_CNT | size;
    tag->address = 0;
    tag->vif0 = PGL_VIF_FLUSH;
    tag->vif1 = PGL_VIF_DIRECT | size;
    PGL_SET((struct PglPacket *)packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG((unsigned int)count));
    ctx->packet = (struct PglPacket *)(packet + 8 + count * 4);
}

void pgluUploadLighting(struct PglContext *ctx)
{
    unsigned int *packet;
    unsigned long scale, lo, hi;
    u_long128 value;
    if (ctx->lightState & PGL_LIGHT_LIST_CHANGED)
        pglUpdateLightList(ctx);
    if (ctx->lightState & PGL_LIGHT_VECTORS_CHANGED)
        pglUpdateLightVectors(ctx);
    if (ctx->lightState & PGL_LIGHT_COLORS_CHANGED)
        pglUpdateLightColors(ctx);

    scale = *(unsigned int *)&ctx->colorScale;
    hi = scale | 0x4300000000000000UL;
    lo = (scale << 32) | scale;
    EE_VU0_LOAD_SCALE_VF10(value, hi, lo);
    vu0LoadVf4(ctx->litAmbient);
    vu0LoadVf5(ctx->litDiffuse[0]);
    vu0LoadVf6(ctx->litDiffuse[1]);
    vu0LoadVf7(ctx->litDiffuse[2]);
    vu0LoadVf8(ctx->litDiffuse[3]);
    vu0LoadVf1(ctx->modelLightDirections[0]);
    vu0LoadVf2(ctx->modelLightDirections[1]);
    vu0LoadVf3(ctx->modelLightDirections[2]);
    vu0ScaleLitColorsByVf10();
    hi = 0x43000000437f0000UL;
    lo = 0x437f0000437f0000UL;
    EE_VU0_LOAD_CLAMP_VF9(value, hi, lo);
    packet = (unsigned int *)ctx->packet;
    packet[0] = PGL_DMA_CNT | 9;
    packet[2] = packet[1] = 0;
    packet[3] = PGL_UNPACK_4_WORDS | PGL_VU_LIGHTING | (9 << 16);
    vu0StoreVf1Memory(packet + 4 * 1);
    vu0StoreVf2Memory(packet + 4 * 2);
    vu0StoreVf3Memory(packet + 4 * 3);
    if (ctx->shadingMode == PGL_SHADE_SPECULAR)
        vu0StoreVf23Memory(packet + 4 * 4);
    else
        vu0StoreVf4Memory(packet + 4 * 4);
    vu0StoreVf5Memory(packet + 4 * 5);
    vu0StoreVf6Memory(packet + 4 * 6);
    vu0StoreVf7Memory(packet + 4 * 7);
    vu0StoreVf8Memory(packet + 4 * 8);
    vu0StoreVf9Memory(packet + 4 * 9);
    ctx->packet = (struct PglPacket *)(packet + 40);
}

void pglResetPaths(void)
{
    *(unsigned int *)VIF0_FBRST = 1;
    *(unsigned int *)VIF1_FBRST = 1;
    vu0ResetBothUnits();
    *(unsigned int *)GIF_CTRL = 1;
    *(unsigned int *)GIF_MODE = 4;
    *(unsigned int *)VIF0_ERR = 6;
    *(unsigned int *)VIF1_ERR = 6;
}

/* Gives every matrix mode the identity matrix and an empty stack. There is no fog, and clipping
   starts at the edges of the picture. */
void pglInitTransform(struct PglContext *ctx)
{
    unsigned int value;

    pgluLoadIdentity();
    EE_VU0_SET_MATRIX_STACKS(PGL_VU0_MODELVIEW_STACK, PGL_VU0_PROJECTION_STACK, PGL_VU0_TEXTURE_STACK);
    EE_VU0_STORE_IDENTITY_SLOT(PGL_VU0_MODELVIEW);
    EE_VU0_STORE_IDENTITY_SLOT(PGL_VU0_PROJECTION);
    EE_VU0_STORE_IDENTITY_SLOT(PGL_VU0_TEXTURE);
    EE_VU0_INIT_CLIP_CONSTANTS(PGL_VU0_LIMITS, PGL_VU0_OFFSET, PGL_VU0_CLIP_SCALE, value);

    ctx->matrixMode = PGL_MODELVIEW;
    ctx->matrixChanged = 1;
    ctx->transformSent = 0;
}

void pgluInitLights(struct PglContext *ctx)
{
    memset(ctx->lights, 0, sizeof(ctx->lights));
    ctx->lights[0].ambient[3] = 1.0f;
    ctx->lights[0].diffuse[0] = 1.0f;
    ctx->lights[0].diffuse[1] = 1.0f;
    ctx->lights[0].diffuse[2] = 1.0f;
    ctx->lights[0].diffuse[3] = 1.0f;
    ctx->lights[0].specular[0] = 1.0f;
    ctx->lights[0].specular[1] = 1.0f;
    ctx->lights[0].specular[2] = 1.0f;
    ctx->lights[0].specular[3] = 1.0f;
    ctx->lights[0].position[2] = 1.0f;
    ctx->lights[0].direction[2] = -1.0f;
    ctx->lights[0].cutoff = 180.0f;
    ctx->lights[0].constant = 1.0f;
    ctx->lights[0].linear = 0.0f;
    ctx->lights[0].quadratic = 1.0f;
    ctx->lights[0].encodedExponent = pglEncodeLightExponent(ctx->lights[0].linear);
    ctx->globalAmbient[0] = 0.2f;
    ctx->globalAmbient[1] = 0.2f;
    ctx->globalAmbient[2] = 0.2f;
    ctx->globalAmbient[3] = 1.0f;
    ctx->lightState = PGL_LIGHT_CHANGES;
    ctx->shadingMode = PGL_SHADE_DIFFUSE;
}

void pgluInitMaterial(struct PglContext *ctx)
{
    memset(ctx->material, 0, sizeof(ctx->material));
    ctx->material[0].ambient[0] = 0.2f;
    ctx->material[0].ambient[1] = 0.2f;
    ctx->material[0].ambient[2] = 0.2f;
    ctx->material[0].ambient[3] = 1.0f;
    ctx->material[0].diffuse[0] = 0.8f;
    ctx->material[0].diffuse[1] = 0.8f;
    ctx->material[0].diffuse[2] = 0.8f;
    ctx->material[0].diffuse[3] = 1.0f;
    ctx->material[0].specular[3] = 1.0f;
    ctx->material[0].emission[3] = 1.0f;
    ctx->material[0].exponent = pglEncodeLightExponent(0.0f);
    ctx->colorMaterial = 0;
    ctx->colorMaterialProperty = PGL_AMBIENT_AND_DIFFUSE;
    ctx->colorMaterialFace = PGL_FRONT;
}

void pgluInitTextureState(struct PglContext *ctx)
{
    unsigned char *alpha = (unsigned char *)&ctx->texa;

    alpha[0] = 0;
    alpha[4] = 128;
    PGL_REGISTER(ctx->texa) &= ~0x8000UL;       /* black stays opaque */
    PGL_REGISTER(ctx->tex0) = 1UL << 34;        /* the texture has alpha */
    PGL_REGISTER(ctx->tex1) = 0x60;             /* linear filters */
    PGL_REGISTER(ctx->tex2) = (1UL << 61) | (PGL_PSMT8 << 20);  /* loads the palette */
    PGL_REGISTER(ctx->miptbp1) = 0;
    PGL_REGISTER(ctx->miptbp2) = 0;
    PGL_REGISTER(ctx->clamp) = 0;
    ctx->dirty |= PGL_DIRTY_TEXA | PGL_DIRTY_CLAMP | PGL_DIRTY_TEX1 | PGL_DIRTY_TEX0 |
                  PGL_DIRTY_MIPTBP1 | PGL_DIRTY_MIPTBP2;
}

void pglInitState(struct PglContext *ctx)
{
    memset(ctx, 0, sizeof(*ctx));
    PGL_REGISTER(ctx->colclamp) |= 1;
    ctx->prmodecont |= 1;
    PGL_REGISTER(ctx->zbuf) &= ~(1UL << 32);
    /* pgluInitTextureState adds the registers of the texture. */
    ctx->dirty = PGL_DIRTY_FRAME | PGL_DIRTY_XYOFFSET | PGL_DIRTY_FBA | PGL_DIRTY_ZBUF |
                 PGL_DIRTY_SCISSOR | PGL_DIRTY_ALPHA | PGL_DIRTY_TEST | PGL_DIRTY_COLCLAMP |
                 PGL_DIRTY_DIMX | PGL_DIRTY_DTHE | PGL_DIRTY_FOGCOL | PGL_DIRTY_PABE |
                 PGL_DIRTY_PRMODECONT | PGL_DIRTY_SCANMSK | PGL_DIRTY_TEXCLUT |
                 PGL_DIRTY_TEXFLUSH;
    ctx->prim = PGL_PRIM_SMOOTH;
    ctx->color = 0xffffffff;
    ctx->texturedColor = 0x80808080;
    ctx->depthNear = 0.0f;
    ctx->depthFar = 1.0f;
    ctx->normal[0] = 0.0f;
    ctx->normal[1] = 0.0f;
    ctx->normal[2] = 1.0f;
    ctx->normal[3] = 0.0f;
    ctx->cullFace = PGL_BACK;
    ctx->frontFace = 0;
    ctx->clipping = 1;
    ctx->cullFaces = 0;
    ctx->program = PGL_VU_DRAW_CLIPPED;
    pgluInitTextureState(ctx);
    pglInitTransform(ctx);
    pgluInitLights(ctx);
    pgluInitMaterial(ctx);
}

void pglInit(void)
{
    struct PglDisplayState *d = &gPglDisplay;
    struct PglContext *ctx = &gPglContext;

    if (gPglInitialized == 1) {
        printf("%s: Called twice.\n", "pglInit");
        return;
    }
    memset(d, 0, sizeof(*d));
    printf("PDI-GL Ver.%u.%02u%c,%s,Feb 14 2000,08:40:04,", 1, 1, 'd', "00111,16,2,2");
    pglResetGraph(PGL_GRAPH_RESET, PGL_INTERLACED, PGL_NTSC, PGL_FRAME_MODE);
    d->interlace = PGL_INTERLACED;
    d->standard = PGL_NTSC;
    d->frame = PGL_FRAME_MODE;
    d->smode2 = 3;
    d->rev = (unsigned char)((*GS_CSR >> 16) & 0xff);
    d->imr = 0xff00;
    pglSetScreenSize(640, 480);
    pglSetDisplayRect(0, 0, 640, 224);
    pglResetPaths();
    pglInitDma();
    pglDecodeMicrocode((unsigned char *)gVu1Microcode, PGL_VU1_PROGRAM_SIZE);
    d->vblank = 0;
    d->vblankId = AddIntcHandler(EE_INTERRUPT_VBLANK, pglVBlankHandler, 0);
    d->vif1Id = AddIntcHandler(EE_INTERRUPT_VIF1, pglVBlankHandler, 0);
    EnableIntc(EE_INTERRUPT_VBLANK);
    EnableIntc(EE_INTERRUPT_VIF1);
    pglInitState(ctx);
    pglUploadVuProgram(0, 0, PGL_VU0_PROGRAM_SIZE, (const unsigned long *)gVu0Microcode);
    pglUploadVuProgram(1, 0, PGL_VU1_PROGRAM_SIZE, (const unsigned long *)gVu1Microcode);
    /* Performance counter 0 counts cycles and counter 1 misses of the data cache, in every
       mode of the processor. */
    eePerfCounterInit(0x8003783e);
    printf("initialized.\n");
    gPglInitialized = 1;
}

void pglResetState(void)
{
    pglInitState(&gPglContext);
}

void pglResetTransform(void)
{
    pglInitTransform(&gPglContext);
}

void pglResetLighting(void)
{
    struct PglContext *ctx = &gPglContext;

    pgluInitLights(ctx);
    pgluInitMaterial(ctx);
}

void pgluResetTextureState(void)
{
    pgluInitTextureState(&gPglContext);
}

/* Calls the program's own handler, if it has set one. */
#define PGL_NOTIFY(handler, argument) \
    do { \
        if (handler) \
            (handler)(argument); \
    } while (0)

int pglVBlankHandler(int cause)
{
    struct PglWaiter *w;
    struct PglDisplayState *d = &gPglDisplay;
    unsigned long a, b;
    unsigned int status, code;

    switch (cause) {
    case EE_INTERRUPT_VBLANK:
        a = eePerfCounterReadReset0();
        b = eePerfCounterReadReset1();
        d->counters[0] += a;
        d->counters[1] += b;
        d->parity = (*EE_GS_CSR_32 >> 13) & 1;
        gPglDisplay.frames++;
        if (d->vblank)
            d->vblank(gPglDisplay.frames);
        for (w = d->waiters; w; w = w->next)
            iWakeupThread(w->id);
        break;
    case EE_INTERRUPT_VIF1:
        status = *(unsigned int *)VIF1_STAT;
        if (!((status >> 11) & 1)) {            /* not stopped by an interrupt code */
            d->interrupt = status;
            EE_EXIT_HANDLER();
            return 1;
        }
        code = *(unsigned int *)VIF1_CODE;
        PGL_NOTIFY(d->vif, code & 0xffff);
        if (!(code & PGL_PATH_WAIT) || --d->vifCount >= 0)
            EE_VIF1_RESUME();
        if ((code & PGL_PATH_SIGNAL) && ++d->gifCount == 0) {
            struct PglDmaChannel *dma;

            PGL_NOTIFY(gPglDisplay.gif, 0x8000);
            dma = PGL_DMA_CHANNEL_GIF;
            dma->qwc = 0;
            dma->chcr |= EE_DMA_START;
        }
        break;
    }
    EE_EXIT_HANDLER();
    return 1;
}

int pglDmaHandler(int channel)
{
    struct PglDmaChannel *dma = gPglDmaChannels[channel];
    struct PglDisplayState *display = &gPglDisplay;
    unsigned int control = dma->chcr;

    if (((control >> 2) & 3) == 1) {            /* a chain; the upper half is its last tag */
        switch ((control >> 28) & 7) {
        case 6:                                 /* returns from a call, if it is in one */
            if ((control >> 4) & 3)
                goto stopped;
            /* fall through */
        case 7:
            display->channel[channel].busy = 0;
            if (channel == PGL_CHANNEL_VIF1)
                PGL_NOTIFY(gPglDisplay.vif, 0);
            if (channel == PGL_CHANNEL_GIF)
                PGL_NOTIFY(gPglDisplay.gif, 0);
            break;
        default:
            if (control & PGL_INTERRUPT) {
                PGL_NOTIFY(display->gif, 0);
                if (!(control & PGL_PATH_WAIT) || --display->gifCount >= 0) {
                    unsigned int chcr = dma->chcr;
                    dma->qwc = 0;
                    dma->chcr = chcr | EE_DMA_START;
                }
                if ((control & PGL_PATH_SIGNAL) && ++display->vifCount == 0) {
                    PGL_NOTIFY(gPglDisplay.vif, 0x8000);
                    EE_VIF1_RESUME();
                }
            } else {
            stopped:
                display->channel[channel].stopped = 1;
                display->channel[channel].busy = 0;
            }
        }
    } else {
        display->channel[channel].busy = 0;
    }
    EE_EXIT_HANDLER();
    return 1;
}

static short gGraphInterlace = 1;
static short gGraphStandard = 2;
static short gGraphFrameMode = 1;
static short gGraphRevision = 3;
static int gGraphVblankCallback = 0;
static int gGraphVblankHandler = 0;

void pglResetGraph(short mode, short interlace, short standard, short frame)
{
    switch (mode) {
    case PGL_GRAPH_RESET:
        *GS_CSR = 0x200;
        gGraphInterlace = interlace;
        gGraphStandard = standard;
        gGraphRevision = (*GS_CSR >> 16) & 0xff;
        GsPutIMR(0xff00);
        gGraphFrameMode = frame != 0;
        if (gGraphVblankCallback) {
            DisableIntc(EE_INTERRUPT_VBLANK);
            RemoveIntcHandler(EE_INTERRUPT_VBLANK, gGraphVblankHandler);
            gGraphVblankCallback = 0;
            gGraphVblankHandler = 0;
        }
        SetGsCrt(interlace & 1, standard & 0xff, frame & 1);
        break;
    case PGL_GRAPH_FLUSH:
        *GS_CSR = 0x100;
        break;
    }
}

void pglDisplayMode(int interlace, int standard, int frame)
{
    struct PglDisplayState *display;

    if (standard != PGL_NTSC)
        printf("%s: Unsupported output mode.\n", "pglDisplayMode");
    display = &gPglDisplay;
    display->interlace = interlace;
    display->standard = standard;
    display->frame = frame;
    if (interlace == PGL_INTERLACED) {
        if (frame == PGL_FRAME_MODE)
            display->smode2 = 3;
        else
            display->smode2 = 1;
    } else {
        display->smode2 = 2;
    }
    SetGsCrt(interlace, standard, frame);
}

struct PgluState gPgluState __attribute__((aligned(8))) = {
    0xe000001800000000UL, 0x1e0, 0,
    0x60, { 0, 0 }, 0, { 0, 0, 0 },
    0, 0, 0, -1, 0x80808080
};

unsigned long gVu1Microcode[1147] = {
#include "vu1_microcode_data.inc"
};

char gLibgraphVersion[16] = "PsIIlibgraph14";
