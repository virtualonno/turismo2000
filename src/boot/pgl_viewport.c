#include "ee_vu0.h"
#include "literals.h"
#include "pgl_context.h"

/* Update only XY in VU0 data memory; the depth transform owns Z. */
#define PGL_STORE_XY(addr, x, y) EE_VU0_STORE_XY(addr, x, y)

void pglField(int mode)
{
    struct PglContext *ctx = &gPglContext;

    switch (mode) {
    case PGL_FIELD_NONE:
        ctx->offset.y = ctx->frame.start.xy.y;
        ctx->dirty |= PGL_DIRTY_XYOFFSET;
        ctx->fieldMode = PGL_FIELD_NONE;
        ctx->fieldEnabled = 0;
        break;
    case PGL_FIELD_CURRENT:
        ctx->offset.y = ctx->frame.start.xy.y + (ctx->field << 3);
        ctx->dirty |= PGL_DIRTY_XYOFFSET;
        ctx->fieldMode = PGL_FIELD_CURRENT;
        ctx->fieldEnabled = 1;
        break;
    case PGL_FIELD_OTHER:
        ctx->offset.y = ctx->frame.start.xy.y + ((1 - ctx->field) << 3);
        ctx->dirty |= PGL_DIRTY_XYOFFSET;
        ctx->fieldMode = PGL_FIELD_OTHER;
        ctx->fieldEnabled = 1;
        break;
    case PGL_FIELD_EVEN:
        ctx->offset.y = ctx->frame.start.xy.y;
        ctx->dirty |= PGL_DIRTY_XYOFFSET;
        ctx->fieldMode = PGL_FIELD_NONE;
        ctx->fieldEnabled = 1;
        break;
    case PGL_FIELD_ODD:
        ctx->offset.y = ctx->frame.start.xy.y + 8;
        ctx->dirty |= PGL_DIRTY_XYOFFSET;
        ctx->fieldMode = PGL_FIELD_NONE;
        ctx->fieldEnabled = 1;
        break;
    default:
        PGL_ERROR("pglField", "Invalid enumerate");
        break;
    }
}

void pglOffsetY(float delta)
{
    struct PglContext *ctx = &gPglContext;
    float converted;
    int offset;

    __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                      : "=f"(converted), "=r"(offset) : "f"(delta * 16.0f));
    ctx->offset.y += offset;
    ctx->dirty |= PGL_DIRTY_XYOFFSET;
}

int pglGetField(void)
{
    struct PglContext *ctx = &gPglContext;

    if (gPglDisplay.frame != PGL_FRAME_MODE)
        return PGL_FIELD_NONE;
    return ctx->field == 0 ? PGL_FIELD_EVEN : PGL_FIELD_ODD;
}

void pglViewport(int x, int y, int width, int height)
{
    struct PglContext *ctx = &gPglContext;
    float sx, sy, ox, oy, mx, my, cx, cy;

    ctx->scissor.x0 = x;
    ctx->scissor.y0 = y;
    ctx->scissor.x1 = x + width - 1;
    ctx->scissor.y1 = y + height - 1;
    ctx->dirty |= PGL_DIRTY_SCISSOR;
    ctx->viewportX = x;
    ctx->viewportY = y;

    sx = width * 0.5f;
    sy = -height * 0.5f;
    /* The frame origin is in sixteenths of a pixel. */
    ox = (ctx->frame.start.xy.x + x * 16 + width * 8) * 0.0625f;
    oy = (ctx->frame.start.xy.y + y * 16 + height * 8) * 0.0625f;

    mx = minFloat(ox, 4096.0f - ox);
    cx = sx / (mx - g_litClipMargin);
    cy = -sy;
    my = minFloat(oy, 4096.0f - oy);
    cy = cy / (my - g_litClipMargin);

    PGL_STORE_XY(PGL_VU0_SCALE, sx, sy);
    PGL_STORE_XY(PGL_VU0_OFFSET, ox, oy);
    PGL_STORE_XY(PGL_VU0_CLIP_SCALE, cx, cy);
    ctx->transformSent = 0;
}

void pglScissor(int x, int y, int width, int height)
{
    struct PglContext *ctx = &gPglContext;

    ctx->scissor.x0 = x;
    ctx->scissor.y0 = y;
    ctx->scissor.x1 = x + width - 1;
    ctx->scissor.y1 = y + height - 1;
    ctx->dirty |= PGL_DIRTY_SCISSOR;
}

void pglDepthBias(float bias)
{
    struct PglContext *ctx = &gPglContext;

    ctx->depthBias = bias;
    pglUpdateDepthRange(ctx);
}

void pglClearColor(float r, float g, float b, float a)
{
    struct PglContext *ctx = &gPglContext;

    ctx->clearColor = pglPackColor(r, g, b, a);
}

void pglClearColorPacked(unsigned int color)
{
    gPglContext.clearColor = color;
}

void pglFillBuffer(struct PglContext *ctx, unsigned long test, unsigned int color,
                   unsigned int depth, struct PglFrame *frame)
{
    unsigned long testReg, zReg, prim;
    struct PglPacket *cursor;
    unsigned int top, bottom;
    int count;

    if (!ctx->path) {
        ctx->dirty |= PGL_DIRTY_TEST & PGL_DIRTY_CONTEXT_1;
        ctx->dirty |= PGL_DIRTY_ZBUF & PGL_DIRTY_CONTEXT_1;
        testReg = GS_REG_TEST;
        zReg = GS_REG_ZBUF;
        prim = PGL_PRIM_SPRITE;
    } else {
        ctx->dirty |= PGL_DIRTY_TEST & PGL_DIRTY_CONTEXT_2;
        ctx->dirty |= PGL_DIRTY_ZBUF & PGL_DIRTY_CONTEXT_2;
        testReg = GS_REG_TEST + 1;
        zReg = GS_REG_ZBUF + 1;
        prim = PGL_PRIM_SPRITE | PGL_PRIM_CONTEXT_2;
    }

    /* A flat rectangle over the whole buffer, in strips of 64 pixels. */
    cursor = ctx->packet + 2;
    PGL_PUT(cursor, testReg, test);
    PGL_PUT(cursor, GS_REG_PRIM, prim);
    PGL_PUT_WORDS(cursor, GS_REG_RGBAQ, color, PGL_Q_ONE);
    PGL_PUT(cursor, zReg,
            PGL_REGISTER(ctx->zbuf) | ((unsigned long)ctx->depthWriteDisabled << 32));

    count = 4;
    top = frame->start.word;
    bottom = (frame->start.xy.x + 1024) | (frame->end.xy.y << 16);
    do {
        PGL_PUT_WORDS(cursor, GS_REG_XYZ3, top, depth);
        PGL_PUT_WORDS(cursor, GS_REG_XYZ2, bottom, depth);
        count += 2;
        top += 1024;
        bottom += 1024;
    } while ((unsigned short)top < frame->end.xy.x);

    pglCloseWrites(ctx, count);
}
