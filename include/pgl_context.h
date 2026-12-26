#ifndef PGL_CONTEXT_H
#define PGL_CONTEXT_H

/* Private state and routines of PGL and PGLU. */

#include <eetypes.h>
#include "c_library.h"
#include "pglu.h"
#include "ee_fpu.h"
#include "pgl_display_state.h"

#define PGL_ERROR(func, msg) do { printf("%s: " msg ".\n", func); } while (0)

#ifdef __cplusplus
extern "C" {
#endif

/* GS registers as the address field of a packed A+D write names them. Where a
   register exists per drawing context this is the first one; the second follows
   it, except for PRIM and the colour and vertex registers, which both share. */
enum {
    GS_REG_PRIM = 0x00, GS_REG_RGBAQ = 0x01, GS_REG_UV = 0x03, GS_REG_XYZF2 = 0x04,
    GS_REG_XYZ2 = 0x05, GS_REG_TEX0 = 0x06, GS_REG_CLAMP = 0x08, GS_REG_XYZF3 = 0x0c,
    GS_REG_XYZ3 = 0x0d, GS_REG_TEX1 = 0x14, GS_REG_TEX2 = 0x16, GS_REG_XYOFFSET = 0x18,
    GS_REG_PRMODECONT = 0x1a, GS_REG_TEXCLUT = 0x1c, GS_REG_SCANMSK = 0x22,
    GS_REG_MIPTBP1 = 0x34, GS_REG_MIPTBP2 = 0x36, GS_REG_TEXA = 0x3b, GS_REG_FOGCOL = 0x3d,
    GS_REG_TEXFLUSH = 0x3f, GS_REG_SCISSOR = 0x40, GS_REG_ALPHA = 0x42, GS_REG_DIMX = 0x44,
    GS_REG_DTHE = 0x45, GS_REG_COLCLAMP = 0x46, GS_REG_TEST = 0x47, GS_REG_PABE = 0x49,
    GS_REG_FBA = 0x4a, GS_REG_FRAME = 0x4c, GS_REG_ZBUF = 0x4e,
    GS_REG_BITBLTBUF = 0x50, GS_REG_TRXPOS = 0x51, GS_REG_TRXREG = 0x52, GS_REG_TRXDIR = 0x53,
    GIF_PACKED_AD = 0x0e        /* register descriptor of a packed A+D tag */
};

/* The bits of the PRIM register: what the vertices form and how it is filled. */
enum {
    PGL_PRIM_TRIANGLE_STRIP = 4,
    PGL_PRIM_TRIANGLE_FAN = 5,
    PGL_PRIM_SPRITE = 6,
    PGL_PRIM_SMOOTH = 0x008,
    PGL_PRIM_TEXTURE = 0x010,
    PGL_PRIM_FOG = 0x020,
    PGL_PRIM_BLEND = 0x040,
    PGL_PRIM_ANTIALIAS = 0x080,
    PGL_PRIM_TEXELS = 0x100,        /* texture coordinates in texels, in UV and not in ST */
    PGL_PRIM_CONTEXT_2 = 0x200      /* the registers of the second drawing context */
};

/* Values of the TEST register for filling a buffer. */
enum {
    PGL_TEST_DEPTH_ALWAYS = 0x30000,    /* every pixel passes the depth test */
    PGL_TEST_DEPTH_ONLY = 0x32001       /* no pixel passes the alpha test, only depth is kept */
};

/* The commands of a DMA tag. The low bits give the number of quadwords. */
enum {
    PGL_DMA_CNT = 0x10000000,       /* the data follow the tag, and the next tag the data */
    PGL_DMA_NEXT = 0x20000000,      /* the next tag stands at the address */
    PGL_DMA_REF = 0x30000000,       /* the data stand at the address, the next tag follows */
    PGL_DMA_END = 0x70000000        /* the last tag */
};

/* The commands of the interface of VU1. */
enum {
    PGL_VIF_NOP = 0x00000000,       /* no operation */
    PGL_VIF_STCYCL = 0x01000000,    /* how UNPACK skips and fills quadwords */
    PGL_VIF_OFFSET = 0x02000000,    /* distance of the two buffers */
    PGL_VIF_BASE = 0x03000000,      /* address of the first buffer */
    PGL_VIF_ITOP = 0x04000000,      /* a number for the program */
    PGL_VIF_STMOD = 0x05000000,     /* how UNPACK adds the row registers */
    PGL_VIF_FLUSHE = 0x10000000,    /* wait for the end of the program */
    PGL_VIF_FLUSH = 0x11000000,     /* and for what it sends to the GS */
    PGL_VIF_FLUSHA = 0x13000000,    /* and for the image data of the GIF */
    PGL_VIF_MSCAL = 0x14000000,     /* start the program at an instruction */
    PGL_VIF_STMASK = 0x20000000,    /* the fields that UNPACK writes; one word follows */
    PGL_VIF_STROW = 0x30000000,     /* the row registers; four words follow */
    PGL_VIF_MPG = 0x4a000000,       /* instructions follow */
    PGL_VIF_DIRECT = 0x50000000,    /* data for the GS follow */
    PGL_VIF_DIRECTHL = 0x51000000   /* image data for the GS follow */
};

/* An interrupt when a DMA tag or a command of the interface is reached. */
#define PGL_INTERRUPT   0x80000000

/* EE DMAC channel register bases matching Sony PS2 SDK <eeregs.h>. */
#define PGL_DMA_CHANNEL_VIF0 ((struct PglDmaChannel *)D0_CHCR)
#define PGL_DMA_CHANNEL_VIF1 ((struct PglDmaChannel *)D1_CHCR)
#define PGL_DMA_CHANNEL_GIF  ((struct PglDmaChannel *)D2_CHCR)

/* UNPACK into the buffer that the program does not read: the size of a vector in the packet,
   and whether the vertex mask applies. */
enum {
    PGL_UNPACK_1_BYTE = 0x6200c000,
    PGL_UNPACK_3_WORDS = 0x6800c000,
    PGL_UNPACK_4_WORDS = 0x6c00c000,
    PGL_UNPACK_4_BYTES = 0x6e00c000,
    PGL_UNPACK_2_WORDS_MASKED = 0x7400c000,
    PGL_UNPACK_4_WORDS_MASKED = 0x7c00c000
};

/* Vertex masks: one keeps w, the other takes every field from the row registers. */
#define PGL_MASK_KEEP_W     0xc0c0c0c0
#define PGL_MASK_ROW        0x55555555

/* What the program finds in each of the two buffers of VU1's data memory. */
enum {
    PGL_VU_VERTICES = 0,            /* 64 at most */
    PGL_VU_TEXCOORDS = 64,          /* w has the lengths of the parts of a strip */
    PGL_VU_COLORS = 128,            /* or the normals of a lit strip */
    PGL_VU_STRIP_TAG = 192,         /* the GIF tag of the strip */
    PGL_VU_TRANSFORM = 193,         /* four columns and the four vectors of VU0 */
    PGL_VU_LIGHTING = 201,          /* light directions and colours, or the reflection */
    PGL_VU_REGISTERS = 210,         /* a packet of register writes */
    PGL_VU_BUFFER_SIZE = 428
};

/* The entries of the program, in instructions. An entry of the first group draws a strip.
   The numbers of the second group lead from it to the same routine with more to do first. */
enum {
    PGL_VU_DRAW_NONE = 0,           /* draw nothing (front and back culled) */
    PGL_VU_DRAW = 163,              /* every triangle as it is */
    PGL_VU_DRAW_CLIPPED = 173,      /* and cut at the borders */
    PGL_VU_DRAW_FRONT = 183,        /* and only those that go round one way */
    PGL_VU_DRAW_BACK = 193,         /* or the other way */

    PGL_VU_WITH_SHADING = 40,       /* added: run the routine that ITOP names */
    PGL_VU_WITH_REGISTERS = 5,      /* subtracted: pass on the register writes */
    PGL_VU_WITH_TRANSFORM = 1       /* subtracted: take over a new transform */
};

/* The shading routines of the program, for ITOP. */
enum {
    PGL_VU_SHADE_LIGHTS = 12,       /* colours from the normals and the lights */
    PGL_VU_SHADE_REFLECTION = 52,   /* texture coordinates from the normals */
    PGL_VU_SHADE_HIGHLIGHT = 100    /* colours of the mirrored light */
};

/* Additional software shading modes dispatched in __pglShading. */
enum {
    PGL_SHADE_DEFAULT = 0,
    PGL_SHADE_UNIMPLEMENTED = 1,
    PGL_SHADE_SOFTWARE = 4
};

/* What stands where in the data memory of VU0, in quadwords. Each matrix mode has a place for its
   matrix; that of the current mode is in vf28 to vf31 meanwhile. vi11 to vi13 point behind the
   matrices that pglPushMatrix has saved. */
enum {
    PGL_VU0_SCALE = 0,              /* half the picture, half the depth range; w: what fog takes */
    PGL_VU0_OFFSET = 1,             /* the middle of picture and depth range; w: what fog leaves */
    PGL_VU0_LIMITS = 2,             /* the largest coordinates; w: the distance where fog begins */
    PGL_VU0_CLIP_SCALE = 3,         /* moves the clipping out to the limits of GS coordinates */
    PGL_VU0_MODELVIEW = 4,
    PGL_VU0_PROJECTION = 8,
    PGL_VU0_TEXTURE = 12,
    PGL_VU0_MODELVIEW_STACK = 20,
    PGL_VU0_PROJECTION_STACK = 84,
    PGL_VU0_TEXTURE_STACK = 92
};

/* One quadword of a packet: a GIF tag or an A+D register write. */
struct PglPacket {
    unsigned long data, reg;
};

/* The same with its data as two words, the way colour and vertex registers take it. */
struct PglWordPacket {
    unsigned int low, high;
    unsigned long reg;
};

struct PglDmaTag {
    unsigned int command;
    unsigned int address;
    unsigned int vif0, vif1;
};

/* Notes about the writes of FRAME and XYOFFSET in the display list, which depend on the
   buffer and the field that it is drawn for. Nothing in the program reads them. */
struct PglFrameWrite {
    struct PglFrameWrite *next;
    struct PglPacket *packet;
    int unused8[2];
};

struct PglOffsetWrite {
    struct PglOffsetWrite *next;
    unsigned long *value;
    int fieldMode;              /* how the field moves the picture */
    int unused12;
};

/* First quadword of a display list. */
struct PglFrameHeader {
    struct PglPacket *path[2];  /* chain of each DMA path */
    struct PglFrameWrite *frameWrites;
    struct PglOffsetWrite *offsetWrites;
};

union PglCorner {
    struct { unsigned short x, y; } xy;
    unsigned int word;
};

/* A frame or accumulation buffer. The corners are GS coordinates, in
   sixteenths of a pixel; the picture is centred on (2048, 2048). */
struct PglFrame {
    unsigned short base;        /* in blocks of 64 words */
    unsigned char stride, format;
    union PglCorner start, end;
    int width, height;
};

/* The first word of a frame is also the half of BITBLTBUF that describes it. */
union PglTransferBuffer {
    struct PglFrame frame;
    unsigned int word;
};

struct PglLight {
    float ambient[4], diffuse[4], specular[4];
    float position[4], direction[4];    /* in eye space; w is 0 for a directional light */
    float materialDiffuse[4], materialSpecular[4];  /* times the front material */
    float modelPosition[4], modelDirection[4];      /* moved back into model space */
    float spotExponent;         /* never read, see encodedExponent */
    float *spotTable;           /* optional; without one the exponent is used */
    float spotScale;            /* index of the table's last entry */
    int encodedExponent;        /* the exponent in the form pglEncodeLightExponent gives */
    float cutoff, cosCutoff;
    float constant, linear, quadratic;              /* attenuation */
    struct PglLight *next;      /* in the list of enabled lights */
    struct PglLight *nextExtra;                     /* in the list of lights VU1 cannot do */
    unsigned char enabled;
    signed char slot;           /* among the four directional lights, or -1 */
};

/* Bits of PglContext.lightState. */
enum {
    PGL_LIGHT_LIST_CHANGED = 1,
    PGL_LIGHT_VECTORS_CHANGED = 2,
    PGL_LIGHT_COLORS_CHANGED = 4,
    PGL_LIGHT_CHANGES = 7,
    PGL_SPECULAR_MATERIAL = 8,
    PGL_SPECULAR_LIGHTS = 0x10,
    PGL_POSITIONAL_LIGHTS = 0x20,
    PGL_LOCAL_VIEWER = 0x40,
    PGL_LIGHTING_ENABLED = 0x80
};

/* Registers to send before the next primitive, PglContext.dirty: one bit per
   register of drawing context 1, the same 16 bits higher for context 2, and
   from bit 32 on the registers they share. The order is that of the context. */
#define PGL_DIRTY_FRAME         0x00010001
#define PGL_DIRTY_XYOFFSET      0x00020002
#define PGL_DIRTY_FBA           0x00040004
#define PGL_DIRTY_ZBUF          0x00080008
#define PGL_DIRTY_SCISSOR       0x00100010
#define PGL_DIRTY_ALPHA         0x00200020
#define PGL_DIRTY_TEST          0x00400040
#define PGL_DIRTY_CLAMP         0x00800080
#define PGL_DIRTY_TEX2          0x01000100
#define PGL_DIRTY_TEX1          0x02000200
#define PGL_DIRTY_TEX0          0x04000400
#define PGL_DIRTY_MIPTBP1       0x08000800
#define PGL_DIRTY_MIPTBP2       0x10001000
#define PGL_DIRTY_COLCLAMP      (1UL << 32)
#define PGL_DIRTY_DIMX          (1UL << 33)
#define PGL_DIRTY_DTHE          (1UL << 34)
#define PGL_DIRTY_FOGCOL        (1UL << 35)
#define PGL_DIRTY_PABE          (1UL << 36)
#define PGL_DIRTY_PRMODECONT    (1UL << 37)
#define PGL_DIRTY_SCANMSK       (1UL << 38)
#define PGL_DIRTY_TEXA          (1UL << 39)
#define PGL_DIRTY_TEXCLUT       (1UL << 40)
#define PGL_DIRTY_TEXFLUSH      (1UL << 41)

/* All bits of one drawing context, and those of the registers they share. */
#define PGL_DIRTY_CONTEXT_1     0x0000ffffUL
#define PGL_DIRTY_CONTEXT_2     0xffff0000UL
#define PGL_DIRTY_SHARED        0xffffffff00000000UL

/* Packets grow from packet towards packetEnd; scratch allocations grow back
   from packetEnd. Both DMA paths put their packets into the same buffer. */
struct PglContext {
    unsigned char matrixMode;
    unsigned char path;                 /* DMA path and GS drawing context */
    unsigned char matrixChanged;
    unsigned char transformSent;        /* VU1 has the current transform */
    struct PglPacket *packet;
    struct PglPacket *packetEnd;
    unsigned short prim;                /* PRIM register without the primitive type */
    unsigned char generateTexcoords, generateColors;
    unsigned long dirty;
    int program;                        /* entry of the VU1 program, 0 to draw nothing */
    int vertexCount, primitiveCount;    /* of the frame so far, never read */
    unsigned int vifMask;               /* STMASK in effect */
    unsigned char lightState, shadingMode;
    unsigned char colorMaterial, normalize;
    unsigned char clipping, cullFaces, unused46, exactClipping, triangleFan;

    /* Directional lights, one component to a row and one light to a column. */
    float eyeLightDirections[3][4] __attribute__((aligned(16)));
    float lightAmbient[4], lightDiffuse[4][4];
    float modelLightDirections[3][4];
    float litAmbient[4], litDiffuse[4][4];  /* times the material */
    unsigned char unused320[16];
    struct PglLight lights[8];
    struct PgluMaterial material[2];    /* front and back */
    /* In model space. Nothing computes eyePosition, so the local viewer stands at the origin. */
    float eyePosition[4], viewDirection[4];
    float globalAmbient[4];
    unsigned char unused2080[16];
    float normal[4];                    /* for strips that have none */
    unsigned char unused2112[16];
    struct PglLight *enabledLights, *extraLights;
    int colorMaterialProperty, colorMaterialFace;
    float colorScale;                   /* 128 with a texture, 255 without */
    unsigned int color;
    unsigned int texturedColor;         /* the same, 0..128, for textured primitives */

    /* Registers both drawing contexts share. */
    struct { unsigned long enable:1, :63; } colclamp;
    unsigned long dimx;
    struct { unsigned long enable:1, :63; } dthe;
    struct { unsigned char r, g, b, unused3[5]; } fogcol;
    unsigned long pabe;
    unsigned long prmodecont;
    struct { unsigned long mask:2, :62; } scanmsk;
    struct { unsigned long ta0:8, :7, aem:1, :16, ta1:8, :24; } texa;
    unsigned long texclut, texflush;

    /* Registers of the drawing context in use. */
    struct { unsigned short base; unsigned char width, format; unsigned int mask; } frameReg;
    struct { unsigned short x, unused2, y, unused6; } offset;
    unsigned long fba;
    struct { unsigned long zbp:9, :15, psm:4, :4, zmsk:1; } zbuf;
    struct { unsigned long x0:11, :5, x1:11, :5, y0:11, :5, y1:11; } scissor;
    struct { unsigned char mode, unused1[3], fix, unused5[3]; } alpha;
    struct { unsigned long ate:1, atst:3, aref:8, afail:2, date:1, datm:1, zte:1, ztst:2; } test;
    struct { unsigned long wms:2, wmt:2, minu:10, maxu:10, minv:10, maxv:10; } clamp;
    struct { unsigned long :20, psm:6, :11, cbp:14, cpsm:4, csm:1, csa:5, cld:3; } tex2;
    struct { unsigned long lcm:1, :1, mxl:3, mmag:1, mmin:3, mtba:1, :9, l:2, :11, k:12; } tex1;
    struct { unsigned long tbp:14, tbw:6, psm:6, tw:4, th:4, tcc:1, tfx:2,
                           cbp:14, cpsm:4, csm:1, csa:5, cld:3; } tex0;
    struct { unsigned long tbp1:14, tbw1:6, tbp2:14, tbw2:6, tbp3:14, tbw3:6; } miptbp1;
    struct { unsigned long tbp4:14, tbw4:6, tbp5:14, tbw5:6, tbp6:14, tbw6:6; } miptbp2;

    struct PglPacket *chainStart, *buffer;
    unsigned int bufferSize;            /* never read */
    struct PglFrameHeader *frameHeader;
    struct PglPacket *tail[2];          /* where each path's chain goes on */
    PglVertexCallback texcoordCallback, colorCallback;
    void (*materialCallback)(int id);
    unsigned int clearColor, clearAccum;
    float clearDepth;
    float nearPlane, farPlane;
    float depthNear, depthFar, depthScale, depthBias;
    unsigned int vertexDepth;           /* Z of primitives without one, fog in the top byte */
    struct PglFrame accum, frame;
    unsigned char unused2460[20];
    int viewportX, viewportY;
    int fieldMode;
    signed char field;                  /* interlaced field to draw (0 even, 1 odd) */
    unsigned char unused2493;
    signed char alphaTextureMode;       /* 1 takes the alpha of indexed textures from the vertex */
    unsigned char fieldEnabled;
    unsigned char inFrame;
    unsigned char pathDisabled[2];
    int cullFace, frontFace;
    unsigned int depthFunc;
    unsigned char depthWriteDisabled, depthTest;
    unsigned char unused2514[46];
};

/* The 64 bits of a register image. */
#define PGL_REGISTER(image) (*(unsigned long *)&(image))

typedef char PglContextSizeCheck[sizeof(struct PglContext) == 0xa00 ? 1 : -1];

extern struct PglContext gPglContext;

/* What PGLU keeps between calls: the register bits that a texture file or a
   strip list may not change, and the text being written. */
struct PgluState {
    unsigned long tex0Kept, tex1Kept, clampKept;
    unsigned short primKept;            /* for strips only if primOverride is set */
    unsigned char unused26[2];
    unsigned char primOverride;         /* nothing sets it */
    unsigned char unused29[3];
    unsigned long fontTex0, fontTex1;
    struct PgluFont *font;
    int previousChar;                   /* for kerning, or -1 */
    unsigned int textColor;             /* white; read nowhere */
    short letterSpacing, lineSpacing;
    struct PglPacket *textStart;        /* packet of the open text, or 0 */
    struct PglPacket *textEnd;
    union PglCorner lineStart, pen;
};

extern struct PgluState gPgluState;

/* Tables. */
extern const char *gPglDmaChannelNames[];
extern unsigned char gPglDepthTests[];         /* GS depth test of each comparison */
/* The registers behind the bits of PglContext.dirty, in the order of its values. */
extern unsigned char gPglSharedRegisters[], gPglContext1Registers[], gPglContext2Registers[];
enum { PGL_VU0_PROGRAM_SIZE = 488, PGL_VU1_PROGRAM_SIZE = 9176 };
extern unsigned char gVu0Microcode[];
extern unsigned char gVu1Microcode[];          /* encoded until pglDecodeMicrocode has run */

/* Start-up, interrupts and DMA. */
void pglInitState(struct PglContext *ctx);
void pglInitTransform(struct PglContext *ctx);
void pgluInitLights(struct PglContext *ctx);
void pgluInitMaterial(struct PglContext *ctx);
void pgluInitTextureState(struct PglContext *ctx);
void pglInitDma(void);
void pglResetDmaChannel(int channel, unsigned int control);
int pglVBlankHandler(int cause);
int pglDmaHandler(int channel);
int __pglDMASync(int channel);
void pglSendDmaBlock(int channel, const unsigned long *data, int qwc);
void pglUploadVuProgram(int vu, int address, int size, const unsigned long *code);
void pglDecodeMicrocode(unsigned char *data, int count);
unsigned int pglNextRandom(void);
void pglSelectVuProgram(struct PglContext *ctx);
void __pglComputeDisplayPtr(struct PglDisplayState *data);

int pglPackDirtyRegisters(struct PglContext *ctx, unsigned int *packet);
void __pglUnpackFlush(struct PglContext *ctx, int address);
void pglSetVertexMask(struct PglContext *ctx, unsigned int mask);
void pglUpdateDepthRange(struct PglContext *ctx);
void pglUpdateTextureAlpha(struct PglContext *ctx);
int __pglSetWritePixelsPacket(struct PglPacket *packet, const union PglTransferBuffer *dst,
                              int x, int y, int width, int height);
void pglFillBuffer(struct PglContext *ctx, unsigned long test, unsigned int color,
                   unsigned int depth, struct PglFrame *frame);
void pglTargetAccum(struct PglContext *ctx);
void pglScaleAccum(struct PglContext *ctx, int alpha, float value);
void pglAccumulate(struct PglContext *ctx, struct PglFrame *dst, struct PglFrame *src, int alpha,
                   float value);
void pglAlignOffset(struct PglContext *ctx);

/* Lights and materials. */
void pglSetLightScalar(struct PglContext *ctx, struct PglLight *light, unsigned int property,
                       float value);
void pglSetLightVector(struct PglContext *ctx, struct PglLight *light, unsigned int property,
                       u_long128 value);
void pglMaterial(struct PglContext *ctx, int face, int property, u_long128 value);
void pglApplyColorMaterial(int face, int property, unsigned int color);
int pglEncodeLightExponent(float value);
float pglPowEncoded(int exponent, float base);

/* Four floats of the caller, who need not align them for a quadword. */
static __inline__ u_long128 pglLoadVector(const float *values)
{
    struct Halves {
        unsigned long low, high;
    } __attribute__((packed));
    const struct Halves *halves = (const struct Halves *)values;
    unsigned long high = halves->high;
    unsigned long low = halves->low;
    u_long128 vector;

    __asm__ volatile ("pcpyld %0, %2, %1" : "=r"(vector) : "r"(low), "r"(high));
    return vector;
}

static __inline__ void pglSetShininess(struct PglContext *ctx, int face, float value)
{
    float shininess = clampFloat(value, 128.0f, 0.0f);
    int exponent = pglEncodeLightExponent(shininess);

    if (face & PGL_FRONT) {
        ctx->material[0].shininess = shininess;
        ctx->material[0].highlightTable = 0;
        ctx->material[0].exponent = exponent;
    }
    if (face & PGL_BACK) {
        ctx->material[1].shininess = shininess;
        ctx->material[1].exponent = exponent;
        ctx->material[1].highlightTable = 0;
    }
    ctx->lightState |= PGL_LIGHT_COLORS_CHANGED;
}

void pglUpdateLightList(struct PglContext *ctx);
void pglUpdateLightVectors(struct PglContext *ctx);
void pglUpdateLightColors(struct PglContext *ctx);
void pgluUploadLighting(struct PglContext *ctx);

/* Primitives. */
void pgluUpdateMatrix(struct PglContext *ctx);
void pgluUploadTransform(struct PglContext *ctx, int address);
void pglSendVertices(struct PglContext *ctx, const float *data, int count);
void pglSendTexCoords(struct PglContext *ctx, const float *data, int count);
void pglSendColors(struct PglContext *ctx, const unsigned int *data, int count);
void pglSendConstantColor(struct PglContext *ctx, int count, int textured);
void pglSendStripLengths(struct PglContext *ctx, int count);
void pglSendStripTag(struct PglContext *ctx, int count, unsigned char textured);
unsigned int *pglGenerateColors(struct PglContext *ctx, const float *vertices, const float *normals,
                                const unsigned int *colors, int count);
float *pglGenerateTexCoords(struct PglContext *ctx, const float *vertices, const float *normals,
                            const float *texcoords, int count);
void pglLightVertices(struct PglContext *ctx, unsigned int *out, float *vertex, float *normal,
                      unsigned int *colors, unsigned int count);
unsigned int *__pglShading(struct PglContext *ctx, const float *vertices, const float *normals,
                           const unsigned int *colors, int count);

/* One triangle of a flare's burst, from the middle of the flare to two corners. The third
   number of a corner is the scale of its x and y. */
struct PgluFlareTriangle {
    float corners[2][4];
    unsigned int rgba[4];
};

extern const struct PgluFlareTriangle gFlareTriangles[72];
extern const float gFlareDiscRotation[2][4];

/* Strip lists, text and flares. */
void pgluDrawTstripList(struct PgluTstripList *list, int program);
void pgluUploadStripLighting(struct PglContext *ctx, unsigned int *strip);
void pgluUploadReflection(struct PglContext *ctx);
void pgluCallMaskedStrip(struct PglContext *ctx, unsigned int *data, int count, int pending);
void pgluBeginText(void);
void pgluEndText(void);
int pgluPutChar(int c);
void pgluDownsampleGlow(struct PgluFlare *flare);
void pgluDrawFlareTriangle(int index);
void pgluDrawFlareBurst(struct PgluFlare *flare);
void pgluDrawGlowDisc(float radius, unsigned int color);
void pgluNormalize3(float *v, float x, float y, float z);
void pgluCross3(float *out, const float *a, const float *b);

/* Returns sine and cosine in vf1. */
void pgluSinCosDegrees(float angle);
void pgluTransformReflectionTexCoords(float *out, const float *vertices, const float *normals,
                                      const float *texcoords, int count);

#ifdef __cplusplus
}
#endif

#define PGL_CHECK_ALIGNMENT(value, func) do { \
    if ((unsigned int)(value) & 15) \
        PGL_ERROR(func, "Bad alignment"); \
} while (0)

#define PGL_CHECK_BUFFER(ctx, func) do { \
    if ((ctx)->packet > (ctx)->packetEnd) \
        PGL_ERROR(func, "DMA buffer exhausted"); \
} while (0)

/* Takes the top of a matrix stack into vf20 to vf23: from vf28 to vf31 while it is the current
   matrix, otherwise from its place in the memory of VU0. */
#define PGL_LOAD_MATRIX(ctx, mode, slot) do { \
    if ((ctx)->matrixMode == (mode)) \
        do { \
            __asm__ volatile ("vmove $vf20, $vf28"); \
            __asm__ volatile ("vmove $vf21, $vf29"); \
            __asm__ volatile ("vmove $vf22, $vf30"); \
            __asm__ volatile ("vmove $vf23, $vf31"); \
        } while (0); \
    else { \
        __asm__ volatile ("ctc2 %0, $vi10" : : "r"(slot)); \
        __asm__ volatile ("vlqi $vf20, ($vi10++)"); \
        __asm__ volatile ("vlqi $vf21, ($vi10++)"); \
        __asm__ volatile ("vlqi $vf22, ($vi10++)"); \
        __asm__ volatile ("vlqi $vf23, ($vi10++)"); \
        __asm__ volatile ("vnop"); \
        __asm__ volatile ("vnop"); \
    } \
} while (0)

#define PGL_LOAD_MODELVIEW(ctx) PGL_LOAD_MATRIX(ctx, PGL_MODELVIEW, PGL_VU0_MODELVIEW)
#define PGL_LOAD_PROJECTION(ctx) PGL_LOAD_MATRIX(ctx, PGL_PROJECTION, PGL_VU0_PROJECTION)

/* Appends the qwc quadwords of an image, which stay where they are. */
#define PGL_APPEND_IMAGE(ctx, qwc, pixels) do { \
    struct PglDmaTag *ref = (struct PglDmaTag *)(ctx)->packet; \
    ref->command = PGL_DMA_REF | (qwc); \
    ref->address = (unsigned int)(pixels); \
    ref->vif1 = PGL_VIF_DIRECTHL | (qwc); \
    ref->vif0 = PGL_VIF_NOP; \
    (ctx)->packet = (struct PglPacket *)(ref + 1); \
} while (0)

/* Closes the chain of the path that is left: it goes on where the buffer is now. */
static __inline__ void pglLinkChain(struct PglPacket *packet, struct PglContext *ctx)
{
    struct PglDmaTag *tag = (struct PglDmaTag *)packet;

    if (tag) {
        tag->command = PGL_DMA_NEXT;
        tag->address = (unsigned int)ctx->chainStart;
        tag->vif1 = tag->vif0 = PGL_VIF_NOP;
    }
}

/* The GIF tag before count register writes that end the packet, and the same when more
   follows. An image tag stands before the quadwords of an image. */
#define PGL_WRITES_TAG(count)       (((count) | 0x8000) | 0x1000000000000000UL)
#define PGL_OPEN_WRITES_TAG(count)  ((count) | 0x1000000000000000UL)
#define PGL_IMAGE_TAG(qwc)          (((qwc) | 0x8000) | 0x0800000000000000UL)
#define PGL_OPEN_IMAGE_TAG(qwc)     (0x0800000000000000UL | (qwc))

/* The second word of a GIF tag: the number of registers in each loop, and with it the PRIM
   register of a drawing. The third word names the registers, four bits each. */
#define PGL_TAG_REGISTERS(count)        ((count) << 28)
#define PGL_TAG_DRAWING(count, prim)    (((count) << 28) | 0x4000 | ((prim) << 15))

/* One register write of a packet, its value as one or as two words. */
#define PGL_SET(packet, address, value) do { \
    (packet)->data = (value); \
    (packet)->reg = (address); \
} while (0)

#define PGL_SET_WORDS(packet, address, lowWord, highWord) do { \
    struct PglWordPacket *write = (struct PglWordPacket *)(packet); \
    write->low = (lowWord); \
    write->high = (highWord); \
    write->reg = (address); \
} while (0)

/* Appends the write of one GS register to a packet. */
#define PGL_PUT(cursor, address, value) do { \
    struct PglPacket *write = (cursor)++; \
    write->data = (value); \
    write->reg = (address); \
} while (0)

/* The same for a register that is given as two words. A colour goes with PGL_Q_ONE where the
   texture coordinates are not to be divided. */
#define PGL_Q_ONE   0x3f800000          /* 1.0f */

#define PGL_PUT_WORDS(cursor, address, lowWord, highWord) do { \
    struct PglWordPacket *write = (struct PglWordPacket *)(cursor)++; \
    write->low = (lowWord); \
    write->high = (highWord); \
    write->reg = (address); \
} while (0)

/* A DMA CNT tag with a VIF DIRECT of size quadwords, the GIF tag included. */
#define PGL_DIRECT_TAG(packet, size) \
    (((unsigned long *)(packet))[0] = PGL_DMA_CNT | (size), \
     ((unsigned long *)(packet))[1] = ((unsigned long)(PGL_VIF_DIRECT | (size)) << 32) | \
                                      PGL_VIF_FLUSH)

/* Ends a packet of count register writes, which start behind the place for its two tags. */
static __inline__ void pglCloseWrites(struct PglContext *ctx, int count)
{
    struct PglPacket *packet = ctx->packet;
    int size = count + 1;

    if (size) {
        PGL_DIRECT_TAG(packet, size);
        ctx->packet = packet + (size + 1);
    }
    PGL_SET(packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG(count));
}

/* Terminates a DMA packet chain if one is active. */
static __inline__ void pglEndChain(struct PglPacket *packet)
{
    struct PglDmaTag *tag = (struct PglDmaTag *)packet;

    if (tag) {
        tag->command = PGL_DMA_END;
        tag->address = 0;
        tag->vif1 = tag->vif0 = PGL_VIF_NOP;
    }
}

#endif
