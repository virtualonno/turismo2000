#include "pgl_context.h"

static unsigned int gPglRandomState = 0x32277070;

void pglColor3f(float red, float green, float blue)
{
    float alpha;
    struct PglContext *ctx = &gPglContext;

    red = clampFloat(red, 1.0f, 0.0f);
    green = clampFloat(green, 1.0f, 0.0f);
    blue = clampFloat(blue, 1.0f, 0.0f);
    alpha = clampFloat(1.0f, 1.0f, 0.0f);

    ctx->color = ({
        float scale = 255.0f;
        unsigned int r = ({ float v = red * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int g = ({ float v = green * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int b = ({ float v = blue * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int a = ({ float v = alpha * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        (a << 24) | (b << 16) | (g << 8) | r;
    });
    ctx->texturedColor = ({
        float scale = 128.0f;
        unsigned int r = ({ float v = red * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int g = ({ float v = green * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int b = ({ float v = blue * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int a = ({ float v = alpha * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        (a << 24) | (b << 16) | (g << 8) | r;
    });
    if (ctx->colorMaterial)
        pglApplyColorMaterial(ctx->colorMaterialFace, ctx->colorMaterialProperty, ctx->color);
}

void pglColor4f(float red, float green, float blue, float alpha)
{
    struct PglContext *ctx = &gPglContext;

    red = clampFloat(red, 1.0f, 0.0f);
    green = clampFloat(green, 1.0f, 0.0f);
    blue = clampFloat(blue, 1.0f, 0.0f);
    alpha = clampFloat(alpha, 1.0f, 0.0f);

    ctx->color = ({
        float scale = 255.0f;
        unsigned int r = ({ float v = red * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int g = ({ float v = green * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int b = ({ float v = blue * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int a = ({ float v = alpha * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        (a << 24) | (b << 16) | (g << 8) | r;
    });
    ctx->texturedColor = ({
        float scale = 128.0f;
        unsigned int r = ({ float v = red * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int g = ({ float v = green * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int b = ({ float v = blue * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        unsigned int a = ({ float v = alpha * scale + 0.5f, c; int i; __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0" : "=f"(c), "=r"(i) : "f"(v)); i; });
        (a << 24) | (b << 16) | (g << 8) | r;
    });
    if (ctx->colorMaterial)
        pglApplyColorMaterial(ctx->colorMaterialFace, ctx->colorMaterialProperty, ctx->color);
}

unsigned int pglNextRandom(void)
{
    return gPglRandomState = gPglRandomState * 0x5d588b65UL + 1;
}

void pglDecodeMicrocode(unsigned char *data, int count)
{
    int i;

    for (i = 0; i < count; ++i)
        *data++ ^= pglNextRandom();
}

int pglPackDirtyRegisters(struct PglContext *ctx, unsigned int *packet)
{
    struct PglPacket *out = (struct PglPacket *)packet;
    unsigned long bits = ctx->dirty >> 32;
    unsigned long *value = (unsigned long *)&ctx->colclamp;
    unsigned char *reg = gPglSharedRegisters;

    /* The registers both drawing contexts share. */
    ctx->dirty &= ~PGL_DIRTY_SHARED;
    for (; bits; value++, reg++, bits >>= 1) {
        if ((int)(bits & 1)) {
            __builtin_memcpy(&out->data, value, sizeof(*value));
            out->reg = *reg;
            out++;
        }
    }

    /* The low two halfwords track the two drawing contexts. TEX2 is sent for
       context 1 only: its bit is dropped for the other. */
    value = (unsigned long *)&ctx->frameReg;
    if (!ctx->path) {
        reg = gPglContext1Registers;
        bits = ctx->dirty & PGL_DIRTY_CONTEXT_1;
        ctx->dirty &= ~PGL_DIRTY_CONTEXT_1;
    } else {
        reg = gPglContext2Registers;
        ctx->dirty &= ~(unsigned long)PGL_DIRTY_TEX2;
        bits = (ctx->dirty >> 16) & PGL_DIRTY_CONTEXT_1;
        ctx->dirty &= ~PGL_DIRTY_CONTEXT_2;
    }

    /* The notes about FRAME and XYOFFSET grow down from the end of the buffer. */
    if ((int)(bits & 1)) {
        struct PglFrameWrite *note = (struct PglFrameWrite *)ctx->packetEnd - 1;

        note->packet = out;
        note->next = ctx->frameHeader->frameWrites;
        ctx->frameHeader->frameWrites = note;
        ctx->packetEnd = (struct PglPacket *)note;
        __builtin_memcpy(&out->data, value, sizeof(*value));
        out->reg = reg[0];
        out++;
    }
    if (bits & 2) {
        int fieldMode = ctx->fieldMode;
        if (fieldMode) {
            struct PglOffsetWrite *note = (struct PglOffsetWrite *)ctx->packetEnd - 1;

            note->next = ctx->frameHeader->offsetWrites;
            note->fieldMode = fieldMode;
            ctx->frameHeader->offsetWrites = note;
            ctx->packetEnd = (struct PglPacket *)note;
            note->value = &out->data;
        }
        __builtin_memcpy(&out->data, value + 1, sizeof(*value));
        out->reg = reg[1];
        out++;
    }

    value += 2;
    reg += 2;
    for (bits >>= 2; bits; value++, reg++, bits >>= 1) {
        if ((int)(bits & 1)) {
            __builtin_memcpy(&out->data, value, sizeof(*value));
            out->reg = *reg;
            out++;
        }
    }
    return ((unsigned int)out - (unsigned int)packet) >> 4;
}

/* The picture is 2,560 clocks wide and 448 lines high. It begins at clock 652 and at line 50
   of the frame, or line 25 of a field. */
void __pglComputeDisplayPtr(struct PglDisplayState *state)
{
    gPglDisplay.pmode = 0x66;           /* the second read circuit alone */
    if (gPglDisplay.standard == PGL_NTSC) {
        int x = state->x, y = state->y;
        int w = state->width, h = state->height;
        int magh = (2560 + state->screenWidth - 1) / state->screenWidth;
        int magv = (448 + state->screenHeight - 1) / state->screenHeight;

        if (gPglDisplay.interlace == PGL_INTERLACED) {
            gPglDisplay.display = (unsigned short)(652 + x * magh) |
                ((unsigned long)((50 + y) & 0xfff) << 12) |
                ((unsigned long)(magh - 1) << 23) |
                ((unsigned long)(magv - 1) << 27) |
                ((unsigned long)(magh * w - 1) << 32) |
                ((unsigned long)(magv * h * 2 - 1) << 44);
        } else {
            gPglDisplay.display = (unsigned short)(652 + x * magh) |
                ((unsigned long)((25 + y) & 0xfff) << 12) |
                ((unsigned long)(magh - 1) << 23) |
                ((unsigned long)(magv - 1) << 27) |
                ((unsigned long)(magh * w - 1) << 32) |
                ((unsigned long)(magv * h - 1) << 44);
        }
    } else {
        printf("%s: Unspported display mode.\n", "__pglComputeDisplayPtr");
    }
    gPglDisplay.bgcolor = 0;
}

unsigned char gPglSharedRegisters[16] = {
    GS_REG_COLCLAMP, GS_REG_DIMX, GS_REG_DTHE, GS_REG_FOGCOL, GS_REG_PABE, GS_REG_PRMODECONT,
    GS_REG_SCANMSK, GS_REG_TEXA, GS_REG_TEXCLUT, GS_REG_TEXFLUSH
};

unsigned char gPglContext1Registers[16] = {
    GS_REG_FRAME, GS_REG_XYOFFSET, GS_REG_FBA, GS_REG_ZBUF, GS_REG_SCISSOR, GS_REG_ALPHA,
    GS_REG_TEST, GS_REG_CLAMP, GS_REG_TEX2, GS_REG_TEX1, GS_REG_TEX0, GS_REG_MIPTBP1,
    GS_REG_MIPTBP2
};

unsigned char gPglContext2Registers[16] = {
    GS_REG_FRAME + 1, GS_REG_XYOFFSET + 1, GS_REG_FBA + 1, GS_REG_ZBUF + 1, GS_REG_SCISSOR + 1,
    GS_REG_ALPHA + 1, GS_REG_TEST + 1, GS_REG_CLAMP + 1, GS_REG_TEX2 + 1, GS_REG_TEX1 + 1,
    GS_REG_TEX0 + 1, GS_REG_MIPTBP1 + 1, GS_REG_MIPTBP2 + 1
};
