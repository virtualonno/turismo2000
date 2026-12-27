#include "ee_vu0.h"
#include "pgl_context.h"

/* Twelve 6-triangle lens-flare star bursts and the 16-gon rotation basis for the flare disc. */
const struct PgluFlareTriangle gFlareTriangles[72] __attribute__((aligned(16))) = {
    { { { -10.67829f, 30.165777f, 0.02646f, 1.0f }, { 31.623123f, 4.896743f, 0.02646f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { -31.463474f, 5.835218f, 0.02646f, 1.0f }, { 11.570858f, 29.834799f, 0.02646f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { -20.785185f, -24.330559f, 0.02646f, 1.0f }, { -20.052265f, 24.938057f, 0.02646f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { 10.67829f, -30.165777f, 0.02646f, 1.0f }, { -31.623123f, -4.896743f, 0.02646f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { 31.463474f, -5.835218f, 0.02646f, 1.0f }, { -11.570858f, -29.834799f, 0.02646f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { 20.785185f, 24.330559f, 0.02646f, 1.0f }, { 20.052265f, -24.938057f, 0.02646f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { -3.308402f, 31.828518f, 0.030694f, 1.0f }, { 31.376572f, -6.285756f, 0.030694f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { -29.218506f, 13.049098f, 0.030694f, 1.0f }, { 21.13191f, 24.03003f, 0.030694f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { -25.910103f, -18.779419f, 0.030694f, 1.0f }, { -10.244661f, 30.315786f, 0.030694f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { 3.308402f, -31.828518f, 0.030694f, 1.0f }, { -31.376572f, 6.285756f, 0.030694f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { 29.218506f, -13.049098f, 0.030694f, 1.0f }, { -21.13191f, -24.03003f, 0.030694f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { 25.910103f, 18.779419f, 0.030694f, 1.0f }, { 10.244661f, -30.315786f, 0.030694f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { -5.260934f, 31.564577f, 0.018247f, 1.0f }, { 31.6508f, -4.714531f, 0.018247f, 1.0f } }, { 87, 87, 87, 128 } },
    { { { -29.966192f, 11.226186f, 0.018247f, 1.0f }, { 19.908304f, 25.053131f, 0.018247f, 1.0f } }, { 87, 87, 87, 128 } },
    { { { -24.70526f, -20.338392f, 0.018247f, 1.0f }, { -11.742497f, 29.767662f, 0.018247f, 1.0f } }, { 87, 87, 87, 128 } },
    { { { 5.260934f, -31.564577f, 0.018247f, 1.0f }, { -31.6508f, 4.714531f, 0.018247f, 1.0f } }, { 87, 87, 87, 128 } },
    { { { 29.966192f, -11.226186f, 0.018247f, 1.0f }, { -19.908304f, -25.053131f, 0.018247f, 1.0f } }, { 87, 87, 87, 128 } },
    { { { 24.70526f, 20.338392f, 0.018247f, 1.0f }, { 11.742497f, -29.767662f, 0.018247f, 1.0f } }, { 87, 87, 87, 128 } },
    { { { 13.213898f, 29.144346f, 0.026168f, 1.0f }, { 27.397245f, -16.534538f, 0.026168f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { -18.632795f, 26.015743f, 0.026168f, 1.0f }, { 28.017954f, 15.45944f, 0.026168f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { -31.846693f, -3.128602f, 0.026168f, 1.0f }, { 0.620709f, 31.993979f, 0.026168f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { -13.213898f, -29.144346f, 0.026168f, 1.0f }, { -27.397245f, 16.534538f, 0.026168f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { 18.632795f, -26.015743f, 0.026168f, 1.0f }, { -28.017954f, -15.45944f, 0.026168f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { 31.846693f, 3.128602f, 0.026168f, 1.0f }, { -0.620709f, -31.993979f, 0.026168f, 1.0f } }, { 114, 114, 114, 128 } },
    { { { -6.853459f, 31.25748f, 0.025627f, 1.0f }, { 31.986528f, 0.928434f, 0.025627f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { -30.496502f, 9.693471f, 0.025627f, 1.0f }, { 15.189217f, 28.165363f, 0.025627f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { -23.643044f, -21.56401f, 0.025627f, 1.0f }, { -16.797312f, 27.23693f, 0.025627f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { 6.853459f, -31.25748f, 0.025627f, 1.0f }, { -31.986528f, -0.928434f, 0.025627f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { 30.496502f, -9.693471f, 0.025627f, 1.0f }, { -15.189217f, -28.165363f, 0.025627f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { 23.643044f, 21.56401f, 0.025627f, 1.0f }, { 16.797312f, -27.23693f, 0.025627f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { 19.617956f, 25.281136f, 0.017462f, 1.0f }, { 22.445063f, -22.808313f, 0.017462f, 1.0f } }, { 68, 68, 68, 128 } },
    { { { -12.085127f, 29.630217f, 0.017462f, 1.0f }, { 30.97511f, 8.033839f, 0.017462f, 1.0f } }, { 68, 68, 68, 128 } },
    { { { -31.703083f, 4.349081f, 0.017462f, 1.0f }, { 8.530047f, 30.842152f, 0.017462f, 1.0f } }, { 68, 68, 68, 128 } },
    { { { -19.617956f, -25.281136f, 0.017462f, 1.0f }, { -22.445063f, 22.808313f, 0.017462f, 1.0f } }, { 68, 68, 68, 128 } },
    { { { 12.085127f, -29.630217f, 0.017462f, 1.0f }, { -30.97511f, -8.033839f, 0.017462f, 1.0f } }, { 68, 68, 68, 128 } },
    { { { 31.703083f, -4.349081f, 0.017462f, 1.0f }, { -8.530047f, -30.842152f, 0.017462f, 1.0f } }, { 68, 68, 68, 128 } },
    { { { -2.859888f, 31.871948f, 0.029451f, 1.0f }, { 31.514967f, -5.550391f, 0.029451f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { -29.03186f, 13.459238f, 0.029451f, 1.0f }, { 20.564262f, 24.517567f, 0.029451f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { -26.171972f, -18.412708f, 0.029451f, 1.0f }, { -10.950704f, 30.067959f, 0.029451f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { 2.859888f, -31.871948f, 0.029451f, 1.0f }, { -31.514967f, 5.550391f, 0.029451f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { 29.03186f, -13.459238f, 0.029451f, 1.0f }, { -20.564262f, -24.517567f, 0.029451f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { 26.171972f, 18.412708f, 0.029451f, 1.0f }, { 10.950704f, -30.067959f, 0.029451f, 1.0f } }, { 69, 69, 69, 128 } },
    { { { 11.707218f, 29.781555f, 0.020965f, 1.0f }, { 28.95626f, -13.621123f, 0.020965f, 1.0f } }, { 94, 94, 94, 128 } },
    { { { -19.937975f, 25.029526f, 0.020965f, 1.0f }, { 26.274368f, 18.266294f, 0.020965f, 1.0f } }, { 94, 94, 94, 128 } },
    { { { -31.645193f, -4.752029f, 0.020965f, 1.0f }, { -2.681892f, 31.887419f, 0.020965f, 1.0f } }, { 94, 94, 94, 128 } },
    { { { -11.707218f, -29.781555f, 0.020965f, 1.0f }, { -28.95626f, 13.621123f, 0.020965f, 1.0f } }, { 94, 94, 94, 128 } },
    { { { 19.937975f, -25.029526f, 0.020965f, 1.0f }, { -26.274368f, -18.266294f, 0.020965f, 1.0f } }, { 94, 94, 94, 128 } },
    { { { 31.645193f, 4.752029f, 0.020965f, 1.0f }, { 2.681892f, -31.887419f, 0.020965f, 1.0f } }, { 94, 94, 94, 128 } },
    { { { 1.943022f, 31.940956f, 0.020949f, 1.0f }, { 31.552544f, -5.33263f, 0.020949f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { -26.690168f, 17.653185f, 0.020949f, 1.0f }, { 20.394464f, 24.65899f, 0.020949f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { -28.63319f, -14.287772f, 0.020949f, 1.0f }, { -11.15808f, 29.99162f, 0.020949f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { -1.943022f, -31.940956f, 0.020949f, 1.0f }, { -31.552544f, 5.33263f, 0.020949f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { 26.690168f, -17.653185f, 0.020949f, 1.0f }, { -20.394464f, -24.65899f, 0.020949f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { 28.63319f, 14.287772f, 0.020949f, 1.0f }, { 11.15808f, -29.99162f, 0.020949f, 1.0f } }, { 64, 64, 64, 128 } },
    { { { 21.205004f, 23.965555f, 0.0287f, 1.0f }, { 23.082909f, -22.162565f, 0.0287f, 1.0f } }, { 80, 80, 80, 128 } },
    { { { -10.152279f, 30.34685f, 0.0287f, 1.0f }, { 30.734798f, 8.909103f, 0.0287f, 1.0f } }, { 80, 80, 80, 128 } },
    { { { -31.35728f, 6.381293f, 0.0287f, 1.0f }, { 7.65189f, 31.071669f, 0.0287f, 1.0f } }, { 80, 80, 80, 128 } },
    { { { -21.205004f, -23.965555f, 0.0287f, 1.0f }, { -23.082909f, 22.162565f, 0.0287f, 1.0f } }, { 80, 80, 80, 128 } },
    { { { 10.152279f, -30.34685f, 0.0287f, 1.0f }, { -30.734798f, -8.909103f, 0.0287f, 1.0f } }, { 80, 80, 80, 128 } },
    { { { 31.35728f, -6.381293f, 0.0287f, 1.0f }, { -7.65189f, -31.071669f, 0.0287f, 1.0f } }, { 80, 80, 80, 128 } },
    { { { -8.913829f, 30.733429f, 0.018235f, 1.0f }, { 31.982126f, 1.069383f, 0.018235f, 1.0f } }, { 127, 127, 127, 128 } },
    { { { -31.072845f, 7.647113f, 0.018235f, 1.0f }, { 15.064951f, 28.232025f, 0.018235f, 1.0f } }, { 127, 127, 127, 128 } },
    { { { -22.159016f, -23.086317f, 0.018235f, 1.0f }, { -16.917175f, 27.162643f, 0.018235f, 1.0f } }, { 127, 127, 127, 128 } },
    { { { 8.913829f, -30.733429f, 0.018235f, 1.0f }, { -31.982126f, -1.069383f, 0.018235f, 1.0f } }, { 127, 127, 127, 128 } },
    { { { 31.072845f, -7.647113f, 0.018235f, 1.0f }, { -15.064951f, -28.232025f, 0.018235f, 1.0f } }, { 127, 127, 127, 128 } },
    { { { 22.159016f, 23.086317f, 0.018235f, 1.0f }, { 16.917175f, -27.162643f, 0.018235f, 1.0f } }, { 127, 127, 127, 128 } },
    { { { -10.810122f, 30.118786f, 0.02874f, 1.0f }, { 31.977352f, 1.203703f, 0.02874f, 1.0f } }, { 117, 117, 117, 128 } },
    { { { -31.488695f, 5.697553f, 0.02874f, 1.0f }, { 14.946239f, 28.295052f, 0.02874f, 1.0f } }, { 117, 117, 117, 128 } },
    { { { -20.678574f, -24.421232f, 0.02874f, 1.0f }, { -17.031115f, 27.091349f, 0.02874f, 1.0f } }, { 117, 117, 117, 128 } },
    { { { 10.810122f, -30.118786f, 0.02874f, 1.0f }, { -31.977352f, -1.203703f, 0.02874f, 1.0f } }, { 117, 117, 117, 128 } },
    { { { 31.488695f, -5.697553f, 0.02874f, 1.0f }, { -14.946239f, -28.295052f, 0.02874f, 1.0f } }, { 117, 117, 117, 128 } },
    { { { 20.678574f, 24.421232f, 0.02874f, 1.0f }, { 17.031115f, -27.091349f, 0.02874f, 1.0f } }, { 117, 117, 117, 128 } }
};

const float gFlareDiscRotation[2][4] __attribute__((aligned(16))) = {
    { 0.9238795f, 0.38268343f, 0.0f, 0.0f },
    { -0.38268343f, 0.9238795f, 0.0f, 0.0f }
};

void pgluDrawTexturedRect(int x0, int y0, int x1, int y1,
                          int uStart, int vStart, int uEnd, int vEnd)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet;
    unsigned long prim;
    unsigned long xy0, xy1;
    int uv0, uv1;
    int shift = 4;

    if (ctx->fieldEnabled)
        shift = 3;
    pgluFlushRegisters();
    prim = (unsigned short)(ctx->prim | PGL_PRIM_SPRITE | PGL_PRIM_TEXTURE | PGL_PRIM_TEXELS);
    xy0 = ctx->frame.start.word + (((unsigned int)y0 << (shift + 16)) | ((unsigned int)x0 << 4));
    xy1 = ctx->frame.start.word + (((unsigned int)y1 << (shift + 16)) | ((unsigned int)x1 << 4));
    uv0 = (((vStart << 4) + 15) << 16) | ((uStart << 4) + 15);
    uv1 = (((vEnd << 4) + 15) << 16) | ((uEnd << 4) + 15);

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

void pgluDownsampleGlow(struct PgluFlare *flare)
{
    int i, w = 64, h = 64, dw = 32, dh = 32;

    pgluResetTextureState();
    pglTexImage(PGL_TEX_LEVEL_0, flare->texture, PGL_PSMCT32, 64);
    pglTexSize(64, 64);
    pglColorPacked(0x80ffffff);
    pglTexParameter(PGL_TEXTURE_MIN_FILTER, PGL_LINEAR);
    pgluFlushRegisters();
    /* The six passes reduce the 64x64 glow through 32, 16, 8, 4, 2, and 1. */
    for (i = 0; i < 6; i++) {
        pgluDrawTexturedRect(0, 0, dw, dh, 0, 0, w, h);
        w = dw;
        h = dh;
        dw /= 2;
        dh /= 2;
        pglRequestTextureFlush();
    }
}

void pgluDrawFlareTriangle(int index)
{
    struct Vertex {
        unsigned int uv[4];
        u_long128 rgba, xyz;
    };
    struct SpritePacket {
        unsigned int tag[4];
        struct Vertex v[3];
    } *packet = (struct SpritePacket *)pglAppendGIFPacket(10);
    u_long128 color;
    int i, j;

    packet->tag[0] = 3 | 0x8000;
    packet->tag[1] = PGL_TAG_DRAWING(3, PGL_PRIM_TRIANGLE_STRIP | PGL_PRIM_SMOOTH |
                                        PGL_PRIM_TEXTURE | PGL_PRIM_BLEND | PGL_PRIM_TEXELS);
    packet->tag[2] = 0x413;     /* UV, RGBAQ, XYZF2 */
    packet->tag[3] = 0;
    /* All three vertices share the triangle's fixed texture coordinate. */
    EE_VU0_LOAD_VF7(gFlareTriangles[index].corners[0]);
    EE_VU0_LOAD_VF8(gFlareTriangles[index].corners[1]);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++)
            packet->v[i].uv[j] = 8;
    }
    color = *(const u_long128 *)gFlareTriangles[index].rgba;
    packet->v[1].rgba = packet->v[2].rgba = 0;
    packet->v[0].rgba = color;
    EE_VU0_FTOI4_VF12_FROM_VF5();
    EE_VU0_STORE_VF12_MEM(&packet->v[0].xyz);
    EE_VU0_OFFSET_FLARE_VF7();
    EE_VU0_STORE_VF12_MEM(&packet->v[1].xyz);
    EE_VU0_OFFSET_FLARE_VF8();
    EE_VU0_STORE_VF12_MEM(&packet->v[2].xyz);
}

void pgluDrawFlareBurst(struct PgluFlare *flare)
{
    int i;

    pgluResetTextureState();
    pglTexImage(PGL_TEX_LEVEL_0, flare->texture, PGL_PSMCT32, 64);
    pglTexSize(64, 64);
    pglTexParameter(PGL_TEXTURE_MAG_FILTER, PGL_NEAREST);
    pgluFlushRegisters();
    for (i = 0; i < 72; i++)
        pgluDrawFlareTriangle(i);
    pglTexParameter(PGL_TEXTURE_MAG_FILTER, PGL_LINEAR);
    pgluFlushRegisters();
}

/* The in-place MMI color expansion writes all 128 bits of the saved register. */
void __attribute__((register_precision(s0,128))) pgluDrawGlowDisc(float radius, unsigned int color)
{
    unsigned int *packet = (unsigned int *)pglAppendGIFPacket(37);
    u_long128 expanded;
    int i, j;
    packet[0] = 18 | 0x8000;
    packet[1] = PGL_TAG_DRAWING(2, PGL_PRIM_TRIANGLE_FAN | PGL_PRIM_SMOOTH | PGL_PRIM_BLEND |
                                   PGL_PRIM_TEXELS);
    packet[2] = 0x41;           /* RGBAQ, XYZF2 */
    packet[3] = 0;
    EE_VU0_EXPAND_COLOR_INPLACE_VF12(color);
    EE_VU0_STORE_VF12_MEM(packet + 4);
    for (i = 0; i < 17; i++) {
        EE_VU0_EXPAND_COLOR_VF12(expanded, 0);
        EE_VU0_STORE_VF12_MEM(packet + 12 + i * 8);
    }
    EE_VU0_INIT_FAN_RADIUS_VF7(radius);
    EE_VU0_MAKE_FAN_VERTEX_VF12();
    EE_VU0_STORE_VF12_MEM(packet + 144);
    EE_VU0_FTOI4_VF12_FROM_VF5();
    EE_VU0_STORE_VF12_MEM(packet + 8);
    for (j = 0; j < 16; j++) {
        EE_VU0_MAKE_FAN_VERTEX_VF12();
        EE_VU0_STORE_VF12_MEM(packet + 16 + j * 8);
        EE_VU0_ROTATE_FAN_STEP_VF7();
    }
}

void pgluDrawFlare(struct PgluFlare *flare, int frame, float alpha, float scale)
{
    unsigned int color = flare->color;
    float radius, screenScale;
    float step;

    if (flare->clip)
        return;

    /* Build the glow in the 64x64 scratch texture, then composite it into frame. */
    step = 1.0f / 32.0f;
    flare->width = gPglContext.frame.width;
    flare->height = gPglContext.frame.height;
    pglSetVertexDepth(0.0f);
    pglDepthMask(0);
    pglDisable(PGL_ALPHA_TEST);

    radius = flare->size;
    screenScale = vu0LoadProjectionAndComputeScreenScale(PGL_VU0_PROJECTION);
    vu0LoadVf5(flare->position);
    /* The fan uses these two columns to rotate each successive vertex. */
    vu0LoadVf9(gFlareDiscRotation[0]);
    vu0LoadVf10(gFlareDiscRotation[1]);
    radius *= scale;
    pglBlendFunc(PGL_BLEND_ADD_ALPHA, 1.0f);
    pgluFlushRegisters();
    pgluDrawGlowDisc(radius, color);
    pgluDrawGlowDisc(radius + radius, color);

    pglColorMask(0, 0, 0, 1);
    pglColorPacked(0);
    pglRect(0, 0, flare->width, flare->height * 2);
    pglColorMask(1, 1, 1, 1);
    pgluFlushRegisters();
    pglColorMask(0, 0, 0, 1);
    pgluFlushRegisters();
    pgluDrawFlareMask(0x80808080, step);
    pglColorMask(1, 1, 1, 1);
    pglDisable(PGL_DEPTH_TEST);

    pglSetDrawFrame(flare->texture, PGL_PSMCT32, 64, 64);
    pglColorPacked(0);
    pglRect(0, 0, 64, 64);
    pglRequestTextureFlush();
    pglColorMask(0, 0, 0, 1);
    pgluCopyFlareMask(flare, frame, screenScale * step);
    pglColorMask(1, 1, 1, 1);
    pglEnable(PGL_DESTINATION_ALPHA_TEST);
    pglDestinationAlphaFunc(PGL_GEQUAL, 0.5f);
    pglColorPacked(color);
    pglRect(0, 0, 64, 64);
    pglRequestTextureFlush();
    pglDisable(PGL_DESTINATION_ALPHA_TEST);

    pglSetDrawFrame(frame, PGL_PSMCT32, flare->width, flare->height);
    pgluResetTextureState();
    pglTexImage(PGL_TEX_LEVEL_0, flare->texture, PGL_PSMCT32, 64);
    pglTexSize(64, 64);
    pgluFlushRegisters();
    pglSetDrawFrame(flare->texture, PGL_PSMCT32, 64, 64);
    pgluFlushRegisters();
    pgluDownsampleGlow(flare);
    pglSetDrawFrame(frame, PGL_PSMCT32, flare->width, flare->height);
    pgluFlushRegisters();
    vu0LoadVf5(flare->position);
    pglBlendFunc(PGL_BLEND_ADD_FIXED, alpha);
    pgluDrawFlareBurst(flare);
    pglEnable(PGL_DEPTH_TEST);
    pglEnable(PGL_ALPHA_TEST);
    pglDepthMask(1);
    pgluResetTextureState();
}

void __attribute__((register_precision(s0,64))) pgluLoadVuTransform(void)
{
    struct PglContext *ctx = &gPglContext;

    if (ctx->matrixChanged)
        pgluUpdateMatrix(ctx);

    EE_VU0_LOAD_CLIP_VF21(PGL_VU0_LIMITS);
    EE_VU0_LOAD_CLIP_VF23(PGL_VU0_SCALE);
    EE_VU0_LOAD_CLIP_VF22(PGL_VU0_OFFSET);
    EE_VU0_LOAD_CLIP_VF20(PGL_VU0_CLIP_SCALE);
    if (ctx->exactClipping)
        vu0SetUnitClipScale();

    vu0SetBiasVf19();
}

void pgluSetMaterial(const struct PgluMaterial *material)
{
    struct PglContext *ctx = &gPglContext;
    *(u_long128 *)ctx->material[0].ambient = *(const u_long128 *)material->ambient;
    *(u_long128 *)ctx->material[0].diffuse = *(const u_long128 *)material->diffuse;
    *(u_long128 *)ctx->material[0].specular = *(const u_long128 *)material->specular;
    *(u_long128 *)ctx->material[0].emission = *(const u_long128 *)material->emission;
    ctx->material[0].shininess = material->shininess;
    ctx->material[0].highlightTable = material->highlightTable;
    ctx->material[0].highlightScale = material->highlightScale;
    ctx->material[0].exponent = material->exponent;
    ctx->lightState |= PGL_LIGHT_COLORS_CHANGED;
}

void pgluSetTextureRegisters(const struct Texture *texture)
{
    struct PglContext *ctx = &gPglContext;
    const unsigned long *registers = (const unsigned long *)texture;
    unsigned long tex0 = registers[0] & ~gPgluState.tex0Kept;
    unsigned long tex1 = registers[1] & ~gPgluState.tex1Kept;
    unsigned long clamp = registers[4];

    tex0 |= (PGL_REGISTER(ctx->tex0) & gPgluState.tex0Kept);
    tex1 |= (PGL_REGISTER(ctx->tex1) & gPgluState.tex1Kept);
    PGL_REGISTER(ctx->tex0) = tex0;
    PGL_REGISTER(ctx->tex1) = tex1;
    PGL_REGISTER(ctx->miptbp1) = registers[2];
    PGL_REGISTER(ctx->miptbp2) = registers[3];
    PGL_REGISTER(ctx->clamp) = (clamp & ~gPgluState.clampKept) |
                               (PGL_REGISTER(ctx->clamp) & gPgluState.clampKept);
    ctx->dirty |= PGL_DIRTY_CLAMP | PGL_DIRTY_TEX1 | PGL_DIRTY_TEX0 |
                  PGL_DIRTY_MIPTBP1 | PGL_DIRTY_MIPTBP2;

    /* A nonzero CLD asks for the palette to be loaded, through TEX2. */
    if (registers[0] & (7UL << 61)) {
        ctx->tex2.cbp = ctx->tex0.cbp;
        ctx->tex2.cpsm = ctx->tex0.cpsm;
        pglClutLoad(ctx->tex0.csa == 0 ? PGL_CLUT_LOAD_TEX0 : PGL_CLUT_LOAD_256_FIRST);
    }
}

struct PgluTstripList *pgluMapTstrip(struct PgluTstripList *list)
{
    int delta = (char *)list - (char *)list->base;
    int i;

    list->base = list;
    if (list->extraPointer)
        RELOCATE(list->extraPointer, delta);
    for (i = 0; i < list->count; i++)
        RELOCATE(list->strips[i].data, delta);
    return list;
}

struct TexFile *pgluMapTexFile(struct TexFile *file)
{
    int delta;

    if (file->magic != TEX_FILE_MAGIC) {
        printf("%s: Bad magic.\n", "pgluMapTexFile");
        return 0;
    }
    delta = (char *)file - (char *)file->base;
    file->base = file;
    if (file->images)
        RELOCATE(file->images, delta);
    return file;
}
