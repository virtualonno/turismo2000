#include "c_library.h"
#include "ee_vu0.h"
#include "pgl_context.h"
#include "pgl_format.h"

void pglSendVertices(struct PglContext *ctx, const float *data, int count)
{
    struct PglDmaTag *tag;

    count = (count + 3) & ~3;
    tag = (struct PglDmaTag *)ctx->packet;
    ctx->packet += 1;
    tag->command = PGL_DMA_REF | ((count * 3) >> 2);
    tag->address = (unsigned int)data;
    tag->vif1 = PGL_UNPACK_3_WORDS | PGL_VU_VERTICES | (count << 16);
    tag->vif0 = PGL_VIF_NOP;
}

void pglSendTexCoords(struct PglContext *ctx, const float *data, int count)
{
    struct PglDmaTag *tag;

    if (ctx->vifMask != PGL_MASK_KEEP_W)
        pglSetVertexMask(ctx, PGL_MASK_KEEP_W);
    count = (count + 1) & ~1;
    tag = (struct PglDmaTag *)ctx->packet;
    ctx->packet += 1;
    tag->command = PGL_DMA_REF | (count >> 1);
    tag->address = (unsigned int)data;
    tag->vif1 = PGL_UNPACK_2_WORDS_MASKED | PGL_VU_TEXCOORDS | (count << 16);
    tag->vif0 = PGL_VIF_NOP;
}

void pglSendColors(struct PglContext *ctx, const unsigned int *data, int count)
{
    struct PglDmaTag *tag;

    count = (count + 3) & ~3;
    tag = (struct PglDmaTag *)ctx->packet;
    ctx->packet += 1;
    tag->command = PGL_DMA_REF | (count >> 2);
    tag->address = (unsigned int)data;
    tag->vif1 = PGL_UNPACK_4_BYTES | PGL_VU_COLORS | (count << 16);
    tag->vif0 = PGL_VIF_NOP;
}

void pglSendStripLengths(struct PglContext *ctx, int count)
{
    struct PglDmaTag *tag;

    tag = (struct PglDmaTag *)ctx->packet;
    tag->command = PGL_DMA_CNT;
    tag->address = 0;
    tag->vif0 = PGL_UNPACK_1_BYTE | PGL_VU_TEXCOORDS | (2 << 16);
    tag->vif1 = (((count - 2) * 3) << 8) | 1;
    ctx->packet += 1;
}

void pglSendStripTag(struct PglContext *ctx, int count, unsigned char textured)
{
    unsigned int prim;
    unsigned int *packet;

    if (ctx->triangleFan)
        prim = ctx->prim | PGL_PRIM_TRIANGLE_FAN;
    else
        prim = ctx->prim | PGL_PRIM_TRIANGLE_STRIP;
    if (textured)
        prim |= PGL_PRIM_TEXTURE;
    else
        prim &= ~PGL_PRIM_TEXTURE;

    packet = (unsigned int *)ctx->packet;
    ctx->packet += 2;
    packet[0] = PGL_DMA_CNT | 1;
    packet[3] = PGL_UNPACK_4_WORDS | PGL_VU_STRIP_TAG | (1 << 16);
    packet[4] = count | 0x8000;
    packet[5] = PGL_TAG_DRAWING(3, prim);
    packet[6] = 0x412;  /* ST, RGBAQ, XYZF2 */
    packet[1] = packet[7] = packet[2] = 0;
}

void pglEmitTriangleStrip(const float *vertices, const float *normals, const unsigned int *colors,
                          const float *texcoords, int count)
{
    struct PglContext *ctx = &gPglContext;
    struct PglDmaTag *tag;
    int entry;

    if (count > 64) {
        printf("%s: Sorry, Too many vertices.\n", "pglTriangleStrip");
        return;
    }
    entry = ctx->program;
    if (!entry)
        return;
    ctx->vertexCount += count;
    if (ctx->matrixChanged)
        pgluUpdateMatrix(ctx);
    if ((signed char)ctx->lightState < 0) {
        if (ctx->lightState & PGL_LIGHT_LIST_CHANGED)
            pglUpdateLightList(ctx);
        if (ctx->lightState & PGL_LIGHT_VECTORS_CHANGED)
            pglUpdateLightVectors(ctx);
    }
    if (ctx->generateTexcoords && ctx->texcoordCallback)
        ctx->texcoordCallback(0, 0, 0, 0, 0);
    pglSendStripTag(ctx, count, texcoords != 0);
    pglSendVertices(ctx, vertices, count);
    pglSendStripLengths(ctx, count);
    if (ctx->generateTexcoords && ctx->texcoordCallback)
        texcoords = pglGenerateTexCoords(ctx, vertices, normals, texcoords, count);
    if (texcoords)
        pglSendTexCoords(ctx, texcoords, count);
    if ((signed char)ctx->lightState < 0) {
        if (texcoords)
            ctx->colorScale = 128.0f;
        else
            ctx->colorScale = 255.0f;
        if (ctx->lightState & PGL_LIGHT_COLORS_CHANGED)
            pglUpdateLightColors(ctx);
        colors = __pglShading(ctx, vertices, normals, colors, count);
    }
    if (ctx->generateColors && ctx->colorCallback)
        colors = pglGenerateColors(ctx, vertices, normals, colors, count);
    if (colors)
        pglSendColors(ctx, colors, count);
    else
        pglSendConstantColor(ctx, count, texcoords != 0);
    if (!ctx->transformSent) {
        pgluUploadTransform(ctx, PGL_VU_TRANSFORM);
        entry -= PGL_VU_WITH_TRANSFORM;
        ctx->transformSent = 1;
    }
    if (ctx->dirty & ~PGL_DIRTY_CONTEXT_2) {
        __pglUnpackFlush(ctx, PGL_VU_REGISTERS);
        entry -= PGL_VU_WITH_REGISTERS;
    }
    tag = (struct PglDmaTag *)ctx->packet;
    ctx->packet += 1;
    tag->command = PGL_DMA_CNT;
    tag->vif0 = PGL_VIF_MSCAL | entry;
    tag->vif1 = PGL_VIF_NOP;
    tag->address = 0;
}

void pglTriangleStrip(const float *vertices, const float *normals, const unsigned int *colors,
                      const float *texcoords, int count)
{
    struct PglContext *ctx = &gPglContext;

    if (count < 3) {
        printf("%s: Less vertices.\n", "pglTriangleStrip");
        return;
    }
    if (!ctx->path)
        pglEmitTriangleStrip(vertices, normals, colors, texcoords, count);
    else
        printf("%s: Sorry, Unsupported path.\n", "pglTriangleStrip");
}

void pglRect(int x0, int y0, int x1, int y1)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet;
    unsigned long prim, xy0, xy1;
    int shift = ctx->fieldEnabled ? 3 : 4;

    pgluFlushRegisters();
    prim = (ctx->prim | PGL_PRIM_SPRITE) & (0xffff & ~PGL_PRIM_TEXTURE);
    xy0 = ctx->frame.start.word + (((unsigned int)y0 << (16 + shift)) | ((unsigned int)x0 << 4));
    xy1 = ctx->frame.start.word + (((unsigned int)y1 << (16 + shift)) | ((unsigned int)x1 << 4));

    packet = ctx->packet;
    PGL_DIRECT_TAG(packet, 5);
    ctx->packet = packet + 6;

    PGL_SET(packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG(4));
    PGL_SET_WORDS(packet + 2, GS_REG_RGBAQ, ctx->color, PGL_Q_ONE);
    PGL_SET(packet + 3, GS_REG_PRIM, prim);
    PGL_SET_WORDS(packet + 4, GS_REG_XYZF3, xy0, ctx->vertexDepth);
    PGL_SET_WORDS(packet + 5, GS_REG_XYZF2, xy1, ctx->vertexDepth);
}

void pglTexRect(int x0, int y0, int x1, int y1, int uStart, int vStart, int uEnd, int vEnd)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet;
    unsigned long prim;
    unsigned long xy0, xy1, uv0, uv1;
    int shift = 4;

    if (ctx->fieldEnabled)
        shift = 3;
    pgluFlushRegisters();
    prim = (unsigned short)(ctx->prim | PGL_PRIM_SPRITE | PGL_PRIM_TEXTURE | PGL_PRIM_TEXELS);
    x0 += (unsigned int)ctx->viewportX;
    x1 += (unsigned int)ctx->viewportX;
    y0 = ((unsigned int)y0 << (shift + 16)) + ((unsigned int)ctx->viewportY << 20);
    y1 = ((unsigned int)y1 << (shift + 16)) + ((unsigned int)ctx->viewportY << 20);
    xy0 = ctx->frame.start.word + (y0 | ((unsigned int)x0 << 4));
    xy1 = ctx->frame.start.word + (y1 | ((unsigned int)x1 << 4));
    uv0 = (int)(((vStart * 16U + 8) << 16) | (uStart * 16U + 8));
    uv1 = (int)(((vEnd * 16U + 8) << 16) | (uEnd * 16U + 8));

    packet = ctx->packet;
    PGL_DIRECT_TAG(packet, 7);
    ctx->packet = packet + 8;

    PGL_SET(packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG(6));
    PGL_SET_WORDS(packet + 2, GS_REG_RGBAQ, ctx->texturedColor, PGL_Q_ONE);
    PGL_SET(packet + 3, GS_REG_PRIM, prim);
    PGL_SET(packet + 4, GS_REG_UV, uv0);
    PGL_SET_WORDS(packet + 5, GS_REG_XYZF3, xy0, ctx->vertexDepth);
    PGL_SET(packet + 6, GS_REG_UV, uv1);
    PGL_SET_WORDS(packet + 7, GS_REG_XYZF2, xy1, ctx->vertexDepth);
}

/* The UV register for the middle of a texel. */
static __inline__ unsigned long packTexelCenter(float u, float v)
{
    int x = (int)(u * 16.0f + 8.0f);
    int y = (int)(v * 16.0f + 8.0f);

    return (int)((unsigned int)y << 16) | x;
}

void pglTexRectf(float x0, float y0, float x1, float y1,
                 float uStart, float vStart, float uEnd, float vEnd)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet;
    unsigned long prim;
    int offsetX, offsetY;
    float scaleY = 16.0f;
    float ox, oy;
    int left, top, right, bottom;
    unsigned long uv0, uv1;

    if (ctx->fieldEnabled)
        scaleY = 8.0f;
    pgluFlushRegisters();
    prim = (unsigned short)(ctx->prim | PGL_PRIM_SPRITE | PGL_PRIM_TEXTURE | PGL_PRIM_TEXELS);
    ox = ctx->viewportX * 16.0f;
    oy = ctx->viewportY * 16.0f;
    offsetX = ctx->frame.start.xy.x;
    left = offsetX + ({
        float value = ox + x0 * 16.0f, converted;
        int result;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(result) : "f"(value));
        result;
    });
    offsetY = ctx->frame.start.xy.y;
    top = offsetY + ({
        float value = oy + y0 * scaleY, converted;
        int result;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(result) : "f"(value));
        result;
    });
    right = offsetX + ({
        float value = ox + x1 * 16.0f, converted;
        int result;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(result) : "f"(value));
        result;
    });
    bottom = offsetY + ({
        float value = oy + y1 * scaleY, converted;
        int result;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(result) : "f"(value));
        result;
    });
    uv0 = packTexelCenter(uStart, vStart);
    uv1 = packTexelCenter(uEnd, vEnd);

    packet = ctx->packet;
    PGL_DIRECT_TAG(packet, 7);
    ctx->packet = packet + 8;

    PGL_SET(packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG(6));
    PGL_SET_WORDS(packet + 2, GS_REG_RGBAQ, ctx->texturedColor, PGL_Q_ONE);
    PGL_SET(packet + 3, GS_REG_PRIM, prim);
    PGL_SET(packet + 4, GS_REG_UV, uv0);
    PGL_SET_WORDS(packet + 5, GS_REG_XYZF3, ((unsigned int)top << 16) | left, ctx->vertexDepth);
    PGL_SET(packet + 6, GS_REG_UV, uv1);
    PGL_SET_WORDS(packet + 7, GS_REG_XYZF2, ((unsigned int)bottom << 16) | right,
                  ctx->vertexDepth);
}

void pglDrawDisc(unsigned int center, unsigned int edge, const float *texcoords,
                 float x, float y, float z, float radius)
{
    float (*vertices)[3] = (float (*)[3])pglAllocatePacket(26);
    unsigned int *colors = (unsigned int *)pglAllocatePacket(9);
    unsigned short prim = gPglContext.prim;
    float dx, dy, nextX, nextY;
    int i;

    gPglContext.prim = (prim | PGL_PRIM_TRIANGLE_FAN) & ~PGL_PRIM_TEXTURE;
    pglMatrixMode(PGL_PROJECTION);
    pglPushMatrix();
    pgluTranslate(x, y, z);
    pgluResetBasis();

    vertices[0][0] = 0.0f;
    vertices[0][1] = 0.0f;
    vertices[0][2] = 0.0f;
    colors[0] = center;
    dx = radius;
    dy = vertices[0][0];
    vertices[1][0] = dx;
    vertices[1][1] = dy;
    vertices[1][2] = dy;
    colors[1] = edge;
    vertices[33][0] = dx;
    vertices[33][1] = dy;
    vertices[33][2] = dy;
    colors[33] = edge;

    /* Rotate the rim clockwise by one thirty-second of a turn. */
    for (i = 2; i < 33; i++) {
        nextX = dx * 0.98078528f + dy * 0.19509032f;
        nextY = dx * -0.19509032f + dy * 0.98078528f;
        vertices[i][0] = nextX;
        vertices[i][1] = nextY;
        vertices[i][2] = 0.0f;
        colors[i] = edge;
        dx = nextX;
        dy = nextY;
    }
    pglTriangleStrip(vertices[0], 0, colors, texcoords, 34);
    pglPopMatrix();
    pglMatrixMode(PGL_MODELVIEW);
    gPglContext.prim = prim;
}

void pglSetVertexDepth(float distance)
{
    struct PglContext *ctx = &gPglContext;
    long zw;
    int z, fog;

    vu0NopBarrier();
    PGL_LOAD_PROJECTION(ctx);
    vu0InitVertexDepthRegisters(distance);
    EE_VU0_LOAD_SLOT_VF21(PGL_VU0_LIMITS);
    EE_VU0_LOAD_SLOT_VF23(PGL_VU0_SCALE);
    EE_VU0_LOAD_SLOT_VF22(PGL_VU0_OFFSET);
    EE_VU0_LOAD_SLOT_VF20(PGL_VU0_CLIP_SCALE);
    if (ctx->exactClipping)
        vu0SetUnitClipScale();
    zw = vu0FinalizeVertexDepthZw();
    z = (int)zw;
    fog = distance <= 0.0f ? 255 : (int)(zw >> 32);
    ctx->vertexDepth = ((unsigned int)fog << 24) | z;
}

void pglSetVertexDepthInt(int depth)
{
    pglSetVertexDepth((float)depth);
}

void __pglUnpackFlush(struct PglContext *ctx, int address)
{
    unsigned int *packet = (unsigned int *)ctx->packet;
    int count = pglPackDirtyRegisters(ctx, packet + 8);
    int unpack;

    if (count > 24)
        printf("%s: Env packet too big.\n", "__pglUnpackFlush");
    unpack = address | PGL_UNPACK_4_WORDS;
    packet[0] = (count + 1) | PGL_DMA_CNT;
    packet[3] = ((count + 1) << 16) | unpack;
    packet[2] = packet[1] = 0;
    PGL_SET((struct PglPacket *)packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG(count));
    ctx->packet = (struct PglPacket *)(packet + 8 + count * 4);
}

void pglSetVertexMask(struct PglContext *ctx, unsigned int mask)
{
    unsigned long command = ((unsigned long)mask << 32) | PGL_VIF_STMASK;
    unsigned long *packet = (unsigned long *)ctx->packet;

    packet[0] = PGL_DMA_CNT;
    packet[1] = command;
    ctx->packet = (struct PglPacket *)(packet + 2);
    ctx->vifMask = mask;
}

int __formatString(int (*emit)(int), int flags, int width, int precision, const char *text)
{
    int trailing = 0;
    int leading = 0;
    int count = 0;
    int length, i;
    char pad;

    length = strlen(text);
    if (precision >= 0 && precision < length)
        length = precision;
    width -= length;
    if (width < 0)
        width = 0;
    if (!(flags & FORMAT_LEFT))
        leading = width;
    else
        trailing = width;
    pad = flags & FORMAT_ZEROS ? '0' : ' ';
    for (i = 0; i < leading; i++) {
        if (emit(pad) < 0)
            return -1;
        count++;
    }
    i = 0;
    if (length > 0) {
        const char *p = text;
        do {
            if (emit(*p) < 0)
                return -1;
            p++;
            count++;
        } while (++i < length);
    }
    for (i = 0; i < trailing; i++) {
        if (emit(' ') < 0)
            return -1;
        count++;
    }
    return count;
}

int __formatDigits(int (*emit)(int), int flags, int width, int precision, char signChar,
                   const char *digits, int length, int base)
{
    char prefix[4];
    int trailing = 0;
    int prefixLength = 0;
    int leading = 0;
    int zeros;
    int i, count;
    int sign = signChar;

    if (width < 0)
        width = 0;
    if (precision < 0)
        precision = 1;
    if (base <= 10) {
        if (sign != '-' && (flags & FORMAT_PLUS))
            sign = '+';
        if (sign)
            prefix[prefixLength++] = sign;
    }
    if (flags & FORMAT_ALTERNATE) {
        if (base >= 8)
            prefix[prefixLength++] = '0';
        if (base >= 16)
            prefix[prefixLength++] = base & 1 ? 'X' : 'x';
    }
    zeros = precision - length;
    if (zeros < 0)
        zeros = 0;
    if (!(length | zeros)) {
        leading = width;
        prefixLength = 0;
    } else {
        i = width - (prefixLength + length) - zeros;
        if (i < 0) {
            zeros += i;
            if (zeros <= 0)
                zeros = length == 0;
        } else if (!(flags & FORMAT_LEFT)) {
            if (flags & FORMAT_ZEROS)
                zeros += i;
            else
                leading = i;
        } else
            trailing = i;
    }
    i = 0;
    count = 0;
    for (; i < leading; i++) {
        if (emit(' ') < 0)
            return -1;
        count++;
    }
    i = 0;
    if (prefixLength > 0) {
        const char *p = prefix;
        do {
            if (emit(*p) < 0)
                return -1;
            p++;
            count++;
        } while (++i < prefixLength);
    }
    for (i = 0; i < zeros; i++) {
        if (emit('0') < 0)
            return -1;
        count++;
    }
    i = 0;
    if (length > 0) {
        const char *p = digits;
        do {
            if (emit(*p) < 0)
                return -1;
            p++;
            count++;
        } while (++i < length);
    }
    for (i = 0; i < trailing; i++) {
        if (emit(' ') < 0)
            return -1;
        count++;
    }
    return count;
}

int __formatDecimal(int (*emit)(int), int flags, int width, int precision, unsigned long value,
                    int sign, int fixed)
{
    char buffer[24];
    int started, length, point, i, ch;

    if (!fixed || precision < 0)
        point = 19;
    else {
        point = 18 - precision;
        if (point < 0)
            point = 19;
    }
    started = 0;
    length = 0;
    for (i = 0; i < 19; i++) {
        unsigned long power = gPowersOfTen[i];
        int digit = 0;
        while (value >= power) {
            value -= power;
            digit++;
        }
        ch = digit + '0';
        if (started || digit || i == point) {
            if (i == point) {
                buffer[length++] = ch;
                ch = '.';
            }
            buffer[length++] = ch;
            started = 1;
        }
    }
    return __formatDigits(emit, flags, width, precision, sign, buffer, length, 10);
}

int __formatOctal(int (*emit)(int), int flags, int width, int precision, unsigned long value,
                  char sign)
{
    char buffer[24];
    int length = 1;
    int started = 0;
    int shift;

    buffer[0] = sign;
    for (shift = 63; shift >= 0; shift -= 3) {
        int digit = (value >> shift) & 7;
        if (started || digit) {
            buffer[length++] = '0' + digit;
            started = 1;
        }
    }
    return __formatDigits(emit, flags, width, precision, buffer[0], buffer + 1, length - 1, 8);
}

unsigned long gPowersOfTen[20] = {
    1000000000000000000UL, 100000000000000000UL, 10000000000000000UL, 1000000000000000UL,
    100000000000000UL, 10000000000000UL, 1000000000000UL, 100000000000UL,
    10000000000UL, 1000000000UL, 100000000UL, 10000000UL, 1000000UL,
    100000UL, 10000UL, 1000UL, 100UL, 10UL, 1UL
};
