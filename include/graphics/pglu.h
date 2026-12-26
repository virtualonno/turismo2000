#ifndef PGLU_H
#define PGLU_H

/* PGLU: matrices, texture files, strip lists, text and flares on top of PGL. */

#include "pgl.h"
#include "pglu_texture.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The current matrix is in vf28 to vf31 of VU0. These routines also change vf1 to vf6. */
void pgluLoadIdentity(void);
void pgluResetBasis(void);
void pgluResetTranslation(void);
void pgluLoadMatrix(const float *matrix);
void pgluStoreMatrix(float *matrix);
void pgluMultMatrix(const float *matrix);
void pgluInvertRigidMatrix(void);
void pgluTranslate(float x, float y, float z);
void pgluScale(float x, float y, float z);
void pgluScaleInverseY(float scale);
void pgluRotateX(float angle);
void pgluRotateY(float angle);
void pgluRotateZ(float angle);
void pgluLookAt(float eyeX, float eyeY, float eyeZ,
                float centerX, float centerY, float centerZ,
                float upX, float upY, float upZ);
void pgluTransformVector(float *out, const float *in);
void pgluOffsetClipPlanes(float offset);
/* Loads viewport and transform into vf19 to vf27 for clip tests on VU0. */
void pgluLoadVuTransform(void);
float pgluSinDegrees(float angle);
float pgluCosDegrees(float angle);

/* Texture files. */
struct TexFile *pgluMapTexFile(struct TexFile *file);
/* Moves the file to another address in GS memory; the pixels are not uploaded. */
struct TexFile *pgluRemapTextures(struct TexFile *file, unsigned int address);
void pgluUploadTextures(struct TexImage *image);
void pgluAppendTextureUpload(struct TexImage *image);
void pgluSetTextureRegisters(const struct Texture *texture);
void pgluResetTextureState(void);
/* Texture coordinates for a picture that shows what is all around: in the middle what lies
   towards the eye, for pgluEnvironmentTexCoords what lies upwards in the world. With a count of
   0 the two only set up vf20 to vf23 for the current model. If out isn't 0 as well, the current
   matrix is taken as the view of the camera, which pgluEnvironmentTexCoords needs first. */
void pgluReflectionTexCoords(float *out, const float *vertices, const float *normals,
                             const float *texcoords, int count);
void pgluEnvironmentTexCoords(float *out, const float *vertices, const float *normals,
                              const float *texcoords, int count);

/* Strip lists. Each strip is a finished block of VIF data for the VU1 program. */
struct PgluStrip {
    unsigned int *data;
    unsigned short size;        /* in quadwords */
    unsigned short material;    /* passed to the material callback, 0 for none */
};

struct PgluTstripList {
    unsigned char *base;        /* address the stored pointers are relative to */
    char *extraPointer;         /* optional pointer rebased by pgluMapTstrip; unread here */
    unsigned short flags;       /* 1 lit, 2 textured by reflection */
    unsigned short count;
    unsigned short vertices, primitives;
    struct PgluStrip strips[1];
};

struct PgluTstripList *pgluMapTstrip(struct PgluTstripList *list);
void pgluCallTstrip(struct PgluTstripList *list);
void pgluSetMaterial(const struct PgluMaterial *material);
void pgluSetMaterialCallback(void (*callback)(int id));
void pgluFlushRegisters(void);

/* Text. */
struct PgluGlyph {
    unsigned long advance:6, x:6, y:6, u:7, v:9, w:6, h:6;
    unsigned long left:8, right:8;      /* edge classes, for kerning */
};

struct PgluFont {
    struct PgluGlyph glyphs[256];
    unsigned char width, height, unused2050;
    unsigned char columns, rows, bits;  /* of the kerning table: classes and bits per entry */
    unsigned char kerning[1];
};

void pgluSelectFont(struct PgluFont *font, const unsigned long *texture);
void pgluTextPosition(int x, int y);
void pgluPrintf(const char *format, ...);

/* A lens flare. The light shines through where the depth test lets a small disc
   at its position reach the destination alpha. */
struct PgluFlare {
    float position[4] __attribute__((aligned(16)));     /* on the screen */
    float size;
    unsigned int color;
    unsigned int clip;          /* clip flags, 0 when the light is on the screen */
    unsigned int texture;       /* GS address of a 64x64 work texture */
    unsigned int width, height;     /* of the frame, set while drawing */
};

void pgluInitFlare(struct PgluFlare *flare, float size, unsigned int color, unsigned int texture);
void pgluProjectFlare(struct PgluFlare *flare, float x, float y, float z);
void pgluDrawFlareMask(unsigned int color, float radius);
void pgluCopyFlareMask(struct PgluFlare *flare, int frame, float radius);
void pgluDrawFlare(struct PgluFlare *flare, int frame, float alpha, float scale);

void pgluDrawTexturedRect(int x0, int y0, int x1, int y1,
                          int uStart, int vStart, int uEnd, int vEnd);

#ifdef __cplusplus
}
#endif

#endif
