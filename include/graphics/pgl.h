#ifndef PGL_H
#define PGL_H

/* PGL: the graphics library over the GS and VU1. Addresses in GS memory are in
   32-bit words, colours are packed as ABGR and angles are in degrees. */

#ifdef __cplusplus
extern "C" {
#endif

struct PglFrameHeader;

/* Capabilities of pglEnable and pglDisable. */
enum {
    PGL_VIF_PATH = 0,               /* the two DMA paths; only between frames */
    PGL_GIF_PATH = 1,
    PGL_TEXTURE = 2,
    PGL_DESTINATION_ALPHA_TEST = 3,
    PGL_ALPHA_TEST = 4,
    PGL_DEPTH_TEST = 5,
    PGL_BLEND = 6,
    PGL_DITHER = 7,
    PGL_FOG = 8,
    PGL_ANTIALIASING = 9,
    PGL_GENERATE_TEXCOORDS = 10,
    PGL_GENERATE_COLORS = 11,
    PGL_COLOR_CLAMP = 12,
    PGL_COLOR_MATERIAL = 13,
    PGL_NORMALIZE = 14,
    PGL_CULL_FACE = 15,
    PGL_UNUSED_16 = 16,             /* stored, but nothing reads it */
    PGL_CLIPPING = 17,
    PGL_GUARD_BAND = 18,            /* clip at the edge of the GS drawing area, not of the view */
    PGL_LIGHTING = 100,
    PGL_LIGHT0 = 101,               /* up to PGL_LIGHT0 + 7 */
    PGL_LIGHT1 = 102,
    PGL_LIGHT2 = 103,
    PGL_TRIANGLE_FAN = 0x10000      /* strips are drawn as fans */
};

/* Buffers of pglClear. */
enum { PGL_COLOR_BUFFER = 1, PGL_DEPTH_BUFFER = 2, PGL_ACCUM_BUFFER = 4 };

/* Matrices of pglMatrixMode. */
enum { PGL_MODELVIEW = 0, PGL_PROJECTION = 1, PGL_TEXTURE_MATRIX = 2 };

/* Comparisons of the alpha and depth tests. */
enum {
    PGL_NEVER = 0, PGL_ALWAYS = 1, PGL_LESS = 2, PGL_LEQUAL = 3,
    PGL_EQUAL = 4, PGL_GEQUAL = 5, PGL_GREATER = 6, PGL_NOTEQUAL = 7
};

/* Blend equations, as the low byte of the GS ALPHA register. */
enum {
    PGL_BLEND_ALPHA = 0x44,                 /* source over destination by source alpha */
    PGL_BLEND_ADD_ALPHA = 0x48,             /* adds source times source alpha */
    PGL_BLEND_ADD_DESTINATION_ALPHA = 0x58, /* adds source times destination alpha */
    PGL_BLEND_SUBTRACT_FIXED = 0x62,        /* takes away source times the given factor */
    PGL_BLEND_FIXED = 0x64,                 /* source over destination by the given factor */
    PGL_BLEND_ADD_FIXED = 0x68,             /* adds source times the given factor */
    PGL_BLEND_SOURCE_FIXED = 0xa8,          /* only the source, times the given factor */
    PGL_BLEND_DESTINATION_FIXED = 0xa9      /* only the destination, times the given factor */
};

/* Operations of pglAccum. */
enum {
    PGL_ACCUM = 0, PGL_ACCUM_LOAD = 1, PGL_ACCUM_ADD = 2,
    PGL_ACCUM_MULTIPLY = 3, PGL_ACCUM_RETURN = 4, PGL_ACCUM_BLEND = 5
};

/* Properties of lights and materials. */
enum {
    PGL_AMBIENT = 0,
    PGL_DIFFUSE = 1,
    PGL_AMBIENT_AND_DIFFUSE = 2,
    PGL_EMISSION = 3,
    PGL_SPECULAR = 4,
    PGL_SPOT_DIRECTION = 5,
    PGL_SPOT_EXPONENT = 6,
    PGL_SPOT_CUTOFF = 7,
    PGL_CONSTANT_ATTENUATION = 8,
    PGL_LINEAR_ATTENUATION = 9,
    PGL_QUADRATIC_ATTENUATION = 10,
    PGL_SHININESS = 11,
    PGL_POSITION = 13
};

/* Faces of pglMaterialfv and pglCullFace. */
enum { PGL_FRONT = 1, PGL_BACK = 2, PGL_FRONT_AND_BACK = 3 };

/* Names of pglLightModelfv. */
enum {
    PGL_LIGHT_MODEL_AMBIENT = 0,
    PGL_LIGHT_MODEL_LOCAL_VIEWER = 1,
    PGL_LIGHT_MODEL_TWO_SIDE = 2
};

/* Modes of pglShadeModel. */
enum { PGL_FLAT = 0, PGL_SMOOTH = 1 };

/* What the VU1 program computes for a lit strip list; see pglShadingMode. */
enum {
    PGL_SHADE_DIFFUSE = 2,          /* ambient and up to four directional lights */
    PGL_SHADE_SPECULAR = 3          /* highlight of the first light, from the reflected view */
};

/* DMA channels of pglSendDmaChain. */
enum { PGL_CHANNEL_VIF0 = 0, PGL_CHANNEL_VIF1 = 1, PGL_CHANNEL_GIF = 2 };

/* What pglAppendInterruptTag makes the two paths do. */
enum {
    PGL_PATH_WAIT = 0x10000,        /* the path stops until the other one has signalled */
    PGL_PATH_SIGNAL = 0x20000       /* signals the other path */
};

/* Fields of pglField, pglScanMask and pglGetField. */
enum {
    PGL_FIELD_NONE = 0, PGL_FIELD_CURRENT = 1, PGL_FIELD_OTHER = 2,
    PGL_FIELD_EVEN = 3, PGL_FIELD_ODD = 4
};

/* Parameters of pglTexParameter: fields of the TEX0, TEX1, CLAMP and TEXA registers. */
enum {
    PGL_TEXTURE_HAS_ALPHA = 0,
    PGL_TEXTURE_FUNCTION = 1,
    PGL_TEXTURE_MIN_FILTER = 2,
    PGL_TEXTURE_MAG_FILTER = 3,
    PGL_TEXTURE_WRAP_S = 4,
    PGL_TEXTURE_WRAP_T = 5,
    PGL_TEXTURE_LOD_FIXED = 6,
    PGL_TEXTURE_MAX_LEVEL = 7,
    PGL_TEXTURE_LOD_K = 8,
    PGL_TEXTURE_LOD_L = 9,
    PGL_TEXTURE_ALPHA0 = 10,
    PGL_TEXTURE_ALPHA1 = 11,
    PGL_TEXTURE_BLACK_TRANSPARENT = 12
};

enum { PGL_MODULATE = 0, PGL_DECAL = 1, PGL_HIGHLIGHT = 2, PGL_HIGHLIGHT2 = 3 };
enum { PGL_NEAREST = 0, PGL_LINEAR = 1 };
enum { PGL_REPEAT = 0, PGL_CLAMP = 1, PGL_REGION_CLAMP = 2, PGL_REGION_REPEAT = 3 };

/* Mipmap levels of pglTexImage (base level in TEX0, levels 1..6 in MIPTBP1/2). */
enum {
    PGL_TEX_LEVEL_0 = 0,
    PGL_TEX_LEVEL_1 = 1,
    PGL_TEX_LEVEL_2 = 2,
    PGL_TEX_LEVEL_3 = 3,
    PGL_TEX_LEVEL_4 = 4,
    PGL_TEX_LEVEL_5 = 5,
    PGL_TEX_LEVEL_6 = 6
};

/* Modes of pglClutLoad. */
enum {
    PGL_CLUT_LOAD_TEX0 = 1,          /* palette format and entry of TEX0 */
    PGL_CLUT_LOAD_16_CURRENT = 2,    /* 16-colour palette at the entry of TEX0 */
    PGL_CLUT_LOAD_16_FIRST = 3,      /* 16-colour palette at the first entry */
    PGL_CLUT_LOAD_256_CURRENT = 4,   /* 256-colour palette at the entry of TEX0 */
    PGL_CLUT_LOAD_256_FIRST = 5      /* 256-colour palette at the first entry */
};

/* Pixel formats of the GS. */
enum {
    PGL_PSMCT32 = 0x00, PGL_PSMCT24 = 0x01, PGL_PSMCT16 = 0x02, PGL_PSMCT16S = 0x0a,
    PGL_PSMT8 = 0x13, PGL_PSMT4 = 0x14, PGL_PSMT8H = 0x1b, PGL_PSMT4HL = 0x24, PGL_PSMT4HH = 0x2c,
    PGL_PSMZ32 = 0x30, PGL_PSMZ24 = 0x31, PGL_PSMZ16 = 0x32, PGL_PSMZ16S = 0x3a
};

struct PglPacket;
struct PglDmaTag;

/* Fills in texture coordinates or colours of a strip that has none of its own. */
typedef void (*PglVertexCallback)(float *out, const float *vertices, const float *normals,
                                  const float *in, int count);

/* Arguments of pglResetGraph and pglDisplayMode. */
enum {
    PGL_GRAPH_RESET = 0, PGL_GRAPH_FLUSH = 1,
    PGL_PROGRESSIVE = 0, PGL_INTERLACED = 1,
    PGL_NTSC = 2,                   /* pglDisplayMode takes nothing else */
    PGL_FIELD_MODE = 0,             /* a field shows every other line of the frame buffer */
    PGL_FRAME_MODE = 1              /* a field shows all of its lines */
};

/* What a failed assertion of the display and movie units calls. */
void pglAssertFailed(const char *expression, const char *file, int line)
    __attribute__((noreturn));

/* Start-up and display. */
void pglInit(void);
void pglResetState(void);
void pglResetTransform(void);
void pglResetLighting(void);
void pglResetPaths(void);
void pglResetGraph(short mode, short interlace, short standard, short frame);
void pglDisplayMode(int interlace, int standard, int frame);
void pglDisplayMask(unsigned char mask);
void pglSetDisplayRect(int dbx, int dby, int width, int height);
void pglSetScreenSize(int width, int height);
void pglSetDisplayBuffer(unsigned int base, int format, int width, int height);
void pglWaitVBlank(void);
/* The field to draw: PGL_FIELD_EVEN or PGL_FIELD_ODD, or PGL_FIELD_NONE in field mode. */
int pglGetField(void);

/* Display lists. */
void pglDMABuffer(struct PglPacket *buffer, unsigned int size);
struct PglFrameHeader *pglNewFrame(void);
void pglEndFrame(void);
void pglExecute(struct PglFrameHeader *frame);
void pglFinish(void);
int pglSyncFrames(int frames);
/* Selects the DMA path that packets go to; each has its own GS drawing context. */
void pglPath(unsigned int path);
unsigned int pglGetPath(void);
struct PglPacket *pglAppendPacket(int qwc);
struct PglPacket *pglAppendGIFPacket(int qwc);
struct PglPacket *pglAllocatePacket(int qwc);
void pglAppendInterruptTag(unsigned int id);
/* Starts a chain on a DMA channel at once, without a display list. */
void pglSendDmaChain(int channel, const struct PglDmaTag *chain);

/* Frame, depth and accumulation buffers. */
void pglSetDrawFrame(unsigned int base, unsigned int format, int width, int height);
void pglSetAccumFrame(unsigned int base, int format, int width, int height);
void pglDepthBuffer(unsigned int base, unsigned int format);
void pglField(int mode);
void pglOffsetY(float delta);
void pglScanMask(int mode);
void pglViewport(int x, int y, int width, int height);
void pglScissor(int x, int y, int width, int height);
void pglClearColor(float r, float g, float b, float a);
void pglClearColorPacked(unsigned int color);
void pglClear(unsigned int mask);
void pglAccum(int op, float value);

/* Drawing state. */
void pglEnable(unsigned int cap);
void pglDisable(unsigned int cap);
void pglAlphaFunc(unsigned int func, float ref);
void pglDestinationAlphaFunc(unsigned int func, float ref);
void pglBlendFunc(unsigned int mode, float ref);
void pglDepthFunc(unsigned int func);
void pglDepthMask(unsigned char enable);
void pglDepthBias(float bias);
void pglColorMask(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void pglSetFrameMask(unsigned int mask);
void pglCullFace(int face);
void pglShadeModel(int mode);
void pglShadingMode(unsigned char mode);
void pglColor3f(float red, float green, float blue);
void pglColor4f(float red, float green, float blue, float alpha);
void pglColorPacked(unsigned int color);
unsigned int pglPackColor(float r, float g, float b, float a);

/* Fog, lights and materials. */
void pglFogRange(float start, float visibility);
unsigned int pglFogColor3f(float r, float g, float b);
unsigned int pglFogColorPacked(unsigned int color);
unsigned int pglGetFogColor(void);
void pglLightfv(unsigned int light, unsigned int property, const float *params);
void pglLightModelfv(unsigned int name, const float *params);
void pglMaterialfv(int face, int property, const float *params);

/* Textures. */
void pglTexImage(int level, unsigned int base, int format, int width);
void pglTexSize(int width, int height);
void pglTexFunction(int function);
void pglTexParameter(int param, int value);
void pglTexRegion(int axis, int min, int max);
void pglSetTexcoordCallback(PglVertexCallback callback);
void pglClutLoad(int mode);
void pglRequestTextureFlush(void);
void pglWritePixels(unsigned int base, int format, int stride, int x, int y,
                    int width, int height, const unsigned char *pixels);

/* Matrices. */
void pglMatrixMode(unsigned int mode);
void pglPushMatrix(void);
void pglPopMatrix(void);
void pglOrtho(float left, float right, float bottom, float top, float zNear, float zFar);
void pglScaledFrustum(float left, float right, float bottom, float top,
                      float zNear, float zFar, float scale);

/* Primitives. */
void pglTriangleStrip(const float *vertices, const float *normals, const unsigned int *colors,
                      const float *texcoords, int count);
void pglEmitTriangleStrip(const float *vertices, const float *normals, const unsigned int *colors,
                          const float *texcoords, int count);
void pglRect(int x0, int y0, int x1, int y1);
void pglTexRect(int x0, int y0, int x1, int y1, int uStart, int vStart, int uEnd, int vEnd);
void pglTexRectf(float x0, float y0, float x1, float y1,
                 float uStart, float vStart, float uEnd, float vEnd);
void pglDrawDisc(unsigned int center, unsigned int edge, const float *texcoords,
                 float x, float y, float z, float radius);
void pglSetVertexDepth(float distance);
void pglSetVertexDepthInt(int depth);

#ifdef __cplusplus
}
#endif

/* The two buffers for display lists: one is filled while the other is sent. */
struct DmaPacketBuffers {
    struct PglPacket *buffers[2];
    int size;                   /* of each, in bytes */
    int current;
#ifdef __cplusplus
    DmaPacketBuffers();
#endif
};

#ifdef __cplusplus
extern "C" {
#endif
extern struct DmaPacketBuffers g_dmaPacketBuffers;
#ifdef __cplusplus
}
#endif

#endif
