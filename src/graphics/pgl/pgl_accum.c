/* Implements PGL colour, depth, and accumulation-buffer clears, blends, and fog state. */
#include "ee_vu0.h"
#include "pgl_context.h"

/* Clears the selected colour, depth, and accumulation buffers. */
void pglClear(unsigned int mask)
{
    struct PglContext *ctx = &gPglContext;

    if (!mask)
        return;
    pgluFlushRegisters();
    if (mask & (PGL_COLOR_BUFFER | PGL_DEPTH_BUFFER)) {
        unsigned int depth = eeFloatToInt(ctx->clearDepth * ctx->depthScale);
        unsigned long test;

        if (!(mask & PGL_COLOR_BUFFER))
            test = PGL_TEST_DEPTH_ONLY;
        else
            test = (mask & PGL_DEPTH_BUFFER) ? PGL_TEST_DEPTH_ALWAYS : 0;
        pglFillBuffer(ctx, test, ctx->clearColor, depth, &ctx->frame);
    }
    if (mask & PGL_ACCUM_BUFFER) {
        pglTargetAccum(ctx);
        pglFillBuffer(ctx, 0, ctx->clearAccum, 0, &ctx->accum);
    }
}

/* Redirects GS frame, scissor, and offset state to the accumulation buffer. */
void pglTargetAccum(struct PglContext *ctx)
{
    unsigned long frame, scissor, offset, clip;
    struct PglPacket *packet, *cursor;
    struct PglFrameWrite *note, *next;
    int x0, x1, y0, y1;

    if (!ctx->path) {
        ctx->dirty |= (PGL_DIRTY_FRAME | PGL_DIRTY_XYOFFSET | PGL_DIRTY_SCISSOR) &
                      PGL_DIRTY_CONTEXT_1;
        frame = GS_REG_FRAME;
        offset = GS_REG_XYOFFSET;
        scissor = GS_REG_SCISSOR;
    } else {
        ctx->dirty |= (PGL_DIRTY_FRAME | PGL_DIRTY_XYOFFSET | PGL_DIRTY_SCISSOR) &
                      PGL_DIRTY_CONTEXT_2;
        frame = GS_REG_FRAME + 1;
        offset = GS_REG_XYOFFSET + 1;
        scissor = GS_REG_SCISSOR + 1;
    }
    packet = ctx->packet;
    PGL_DIRECT_TAG(packet, 4);
    ctx->packet = packet + 5;
    cursor = packet + 1;
    PGL_PUT(cursor, GIF_PACKED_AD, PGL_WRITES_TAG(3));
    note = (struct PglFrameWrite *)ctx->packetEnd - 1;
    note->packet = cursor;
    next = ctx->frameHeader->frameWrites;
    ctx->frameHeader->frameWrites = note;
    note->next = next;
    ctx->packetEnd = (struct PglPacket *)note;
    PGL_PUT(cursor, frame,
            (ctx->accum.format << 24) | (ctx->accum.stride << 16) | (ctx->accum.base >> 5));
    /* Convert exclusive clip bounds to inclusive GS limits. */
    clip = PGL_REGISTER(ctx->scissor);
    x0 = (int)(clip & 2047) * ctx->accum.width / ctx->frame.width;
    x1 = ((int)((clip >> 16) & 2047) + 1) * ctx->accum.width / ctx->frame.width - 1;
    y0 = (int)((clip >> 32) & 2047) * ctx->accum.height / ctx->frame.height;
    y1 = ((int)((clip >> 48) & 2047) + 1) * ctx->accum.height / ctx->frame.height - 1;
    PGL_PUT_WORDS(cursor, scissor, (x1 << 16) | x0, (y1 << 16) | y0);
    PGL_SET_WORDS(cursor, offset, ctx->accum.start.xy.x, ctx->accum.start.xy.y);
}

/* Blends a constant alpha over the accumulation buffer in horizontal strips. */
void pglScaleAccum(struct PglContext *ctx, int alpha, float value)
{
    float scaled = clampFloat(value * 128.0f, 255.0f, 0.0f);
    long fixed;
    unsigned long testReg, alphaReg, prim;
    struct PglPacket *cursor;
    unsigned long xy0, xy1;
    int count;

    fixed = eeFloatToInt(scaled);

    if (!ctx->path) {
        ctx->dirty |= PGL_DIRTY_DTHE | ((PGL_DIRTY_ALPHA | PGL_DIRTY_TEST) & PGL_DIRTY_CONTEXT_1);
        testReg = GS_REG_TEST;
        alphaReg = GS_REG_ALPHA;
        prim = PGL_PRIM_SPRITE | PGL_PRIM_BLEND;
    } else {
        ctx->dirty |= PGL_DIRTY_DTHE | ((PGL_DIRTY_ALPHA | PGL_DIRTY_TEST) & PGL_DIRTY_CONTEXT_2);
        testReg = GS_REG_TEST + 1;
        alphaReg = GS_REG_ALPHA + 1;
        prim = PGL_PRIM_SPRITE | PGL_PRIM_BLEND | PGL_PRIM_CONTEXT_2;
    }

    /* Draw the accumulation buffer in 64-pixel strips. */
    cursor = ctx->packet + 2;
    PGL_PUT(cursor, GS_REG_DTHE, 0);
    PGL_PUT(cursor, testReg, 0);
    PGL_PUT_WORDS(cursor, alphaReg, alpha, (int)fixed);
    PGL_PUT(cursor, GS_REG_PRIM, prim);
    PGL_PUT_WORDS(cursor, GS_REG_RGBAQ, 0xffffffff, PGL_Q_ONE);

    count = 5;
    xy0 = ctx->accum.start.word;
    xy1 = (ctx->accum.start.xy.x + 1024) | (ctx->accum.end.xy.y << 16);
    do {
        PGL_PUT(cursor, GS_REG_XYZ3, xy0);
        PGL_PUT(cursor, GS_REG_XYZ2, xy1);
        count += 2;
        xy0 += 1024;
        xy1 += 1024;
    } while ((xy0 & 0xffff) < ctx->accum.end.xy.x);

    pglCloseWrites(ctx, count);
}

/* Blends one PGL frame into another with textured 64-pixel strip passes. */
void pglAccumulate(struct PglContext *ctx, struct PglFrame *destination, struct PglFrame *src,
                   int alpha, float value)
{
    float scaled = clampFloat(value * 128.0f, 255.0f, 0.0f);
    long fixed;
    unsigned long testReg, alphaReg, prim, tex0Reg, tex1Reg, clampReg;
    struct PglPacket *cursor;
    int count;
    unsigned int x, y0, y1;

    fixed = eeFloatToInt(scaled);

    if (!ctx->path) {
        /* Mark context-specific registers dirty before the pass. */
        ctx->dirty |= PGL_DIRTY_DTHE |
                        ((PGL_DIRTY_ALPHA | PGL_DIRTY_TEST | PGL_DIRTY_CLAMP |
                          PGL_DIRTY_TEX1 | PGL_DIRTY_TEX0) & PGL_DIRTY_CONTEXT_1);
        testReg = GS_REG_TEST;
        alphaReg = GS_REG_ALPHA;
        tex0Reg = GS_REG_TEX0;
        tex1Reg = GS_REG_TEX1;
        clampReg = GS_REG_CLAMP;
        prim = PGL_PRIM_SPRITE | PGL_PRIM_TEXTURE | PGL_PRIM_BLEND | PGL_PRIM_TEXELS;
    } else {
        ctx->dirty |= PGL_DIRTY_DTHE |
                        ((PGL_DIRTY_ALPHA | PGL_DIRTY_TEST | PGL_DIRTY_CLAMP |
                          PGL_DIRTY_TEX1 | PGL_DIRTY_TEX0) & PGL_DIRTY_CONTEXT_2);
        testReg = GS_REG_TEST + 1;
        alphaReg = GS_REG_ALPHA + 1;
        tex0Reg = GS_REG_TEX0 + 1;
        tex1Reg = GS_REG_TEX1 + 1;
        clampReg = GS_REG_CLAMP + 1;
        prim = PGL_PRIM_SPRITE | PGL_PRIM_TEXTURE | PGL_PRIM_BLEND | PGL_PRIM_TEXELS |
               PGL_PRIM_CONTEXT_2;
    }

    cursor = ctx->packet + 2;
    PGL_PUT(cursor, GS_REG_TEXFLUSH, 0);
    PGL_PUT(cursor, GS_REG_DTHE, 0);
    PGL_PUT(cursor, testReg, 0);
    PGL_PUT_WORDS(cursor, alphaReg, alpha, (int)fixed);
    PGL_PUT(cursor, tex1Reg, 1);
    PGL_PUT(cursor, tex0Reg,
            (unsigned long)src->base | ((unsigned long)src->stride << 14) |
            ((unsigned long)src->format << 20) | (10UL << 26) | (10UL << 30) | (1UL << 34));
    PGL_PUT(cursor, clampReg, 0);
    PGL_PUT(cursor, GS_REG_PRIM, prim);
    PGL_PUT_WORDS(cursor, GS_REG_RGBAQ, 0x80808080, PGL_Q_ONE);

    count = 9;
    y0 = destination->start.xy.y;
    y1 = destination->end.xy.y;
    x = destination->start.xy.x;
    do {
        unsigned int x1 = x + 1024;
        unsigned int texU0 = ((x - destination->start.xy.x + 8) * src->width) / destination->width;
        unsigned int texU1 = ((x1 - destination->start.xy.x + 8) * src->width) / destination->width;
        unsigned int texV0 = ((y0 - destination->start.xy.y + 8) * src->height) / destination->height;
        unsigned int texV1 = ((y1 - destination->start.xy.y + 8) * src->height) / destination->height;

        PGL_PUT(cursor, GS_REG_UV, (unsigned int)((texV0 << 16) | texU0));
        PGL_PUT(cursor, GS_REG_XYZ3, (unsigned int)((y0 << 16) | x));
        PGL_PUT(cursor, GS_REG_UV, (unsigned int)((texV1 << 16) | texU1));
        PGL_PUT(cursor, GS_REG_XYZ2, (unsigned int)((y1 << 16) | x1));
        count += 4;
        x = x1;
    } while (x < destination->end.xy.x);

    pglCloseWrites(ctx, count);
}

/* Emits an integer-pixel XY offset for an accumulation pass. */
void pglAlignOffset(struct PglContext *ctx)
{
    unsigned long reg, xyoffset;
    struct PglPacket *packet;

    if (!ctx->path) {
        ctx->dirty |= PGL_DIRTY_XYOFFSET & PGL_DIRTY_CONTEXT_1;
        reg = GS_REG_XYOFFSET;
    } else {
        ctx->dirty |= PGL_DIRTY_XYOFFSET & PGL_DIRTY_CONTEXT_2;
        reg = GS_REG_XYOFFSET + 1;
    }
    /* Remove the fractional Y offset for accumulation. */
    xyoffset = PGL_REGISTER(ctx->offset);
    xyoffset &= ~(15UL << 32);
    packet = ctx->packet;
    PGL_DIRECT_TAG(packet, 2);
    ctx->packet = packet + 3;
    PGL_SET(packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG(1));
    PGL_SET(packet + 2, reg, xyoffset);
}

/* Dispatches the requested accumulation operation and blend factor. */
void pglAccum(int op, float value)
{
    struct PglContext *ctx = &gPglContext;

    pgluFlushRegisters();
    switch (op) {
    case PGL_ACCUM:
        pglTargetAccum(ctx);
        if (value > 0.0f)
            pglAccumulate(ctx, &ctx->accum, &ctx->frame, PGL_BLEND_ADD_FIXED, value);
        else
            pglAccumulate(ctx, &ctx->accum, &ctx->frame, PGL_BLEND_SUBTRACT_FIXED, -value);
        break;
    case PGL_ACCUM_LOAD:
        pglTargetAccum(ctx);
        pglAccumulate(ctx, &ctx->accum, &ctx->frame, PGL_BLEND_SRC_FIXED, value);
        break;
    case PGL_ACCUM_ADD:
        pglTargetAccum(ctx);
        if (value > 0.0f)
            pglScaleAccum(ctx, PGL_BLEND_ADD_FIXED, value);
        else
            pglScaleAccum(ctx, PGL_BLEND_SUBTRACT_FIXED, -value);
        break;
    case PGL_ACCUM_MULTIPLY:
        pglTargetAccum(ctx);
        pglScaleAccum(ctx, PGL_BLEND_DESTINATION_FIXED, value);
        break;
    case PGL_ACCUM_RETURN:
        pglAlignOffset(ctx);
        pglAccumulate(ctx, &ctx->frame, &ctx->accum, PGL_BLEND_SRC_FIXED, value);
        break;
    case PGL_ACCUM_BLEND:
        pglTargetAccum(ctx);
        pglAccumulate(ctx, &ctx->accum, &ctx->frame, PGL_BLEND_FIXED, value);
        break;
    default:
        PGL_ERROR("pglAccum", "Invalid enumerate");
        break;
    }
}

/* Clamps and stores the RGB fog colour, returning the previous packed value. */
unsigned int pglFogColor3f(float r, float g, float b)
{
    struct PglContext *ctx = &gPglContext;
    unsigned int previous = pglGetFogColor();

    r = clampFloat(r, 1.0f, 0.0f);
    g = clampFloat(g, 1.0f, 0.0f);
    b = clampFloat(b, 1.0f, 0.0f);
    ctx->fogcol.r = eeFloatToInt(r * 255.0f);
    ctx->fogcol.g = eeFloatToInt(g * 255.0f);
    ctx->fogcol.b = eeFloatToInt(b * 255.0f);
    ctx->dirty |= PGL_DIRTY_FOGCOL;
    return previous;
}

/* Stores a packed RGB fog colour and returns the previous packed value. */
unsigned int pglFogColorPacked(unsigned int color)
{
    struct PglContext *ctx = &gPglContext;
    unsigned int previous = pglGetFogColor();

    ctx->fogcol.r = color;
    ctx->fogcol.g = color >> 8;
    ctx->fogcol.b = color >> 16;
    ctx->dirty |= PGL_DIRTY_FOGCOL;
    return previous;
}

/* Stores fog visibility and start-distance parameters in VU0 state. */
void pglFogRange(float start, float visibility)
{
    float level, inverse;
    u_long128 value;

    start = maxFloat(start, 0.0f);
    level = clampFloat(visibility * 255.0f, 255.0f, 0.0f);
    inverse = 255.0f - level;

    /* Store fog parameters in the W lanes of the VU0 vectors. */
    EE_VU0_STORE_FOG_RANGE(PGL_VU0_OFFSET, PGL_VU0_SCALE, PGL_VU0_LIMITS,
                           level + 0.1f, inverse, start, value);
}

/* Returns the current fog RGB channels packed into a colour word. */
unsigned int pglGetFogColor(void)
{
    struct PglContext *ctx = &gPglContext;

    return ctx->fogcol.r | (ctx->fogcol.g << 8) | (ctx->fogcol.b << 16);
}
