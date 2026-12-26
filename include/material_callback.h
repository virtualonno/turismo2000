#ifndef MATERIAL_CALLBACK_H
#define MATERIAL_CALLBACK_H

#include "pglu_texture.h"

/* The material id of a strip packs a texture and a material, both counted from
   1; 0 leaves the current one in place. */
static inline int getMaterialIdTexture(int id) { return id & 511; }
static inline int getMaterialIdMaterial(int id) { return (id >> 9) & 127; }

/* Selects texture and material for the strips of a mesh. */
struct MaterialCallback {
    enum { ReflectionTexture = 511 };

    int bank;                   /* texture file in use, -1 for none */
    int texture, material;      /* in use, 0 for none */
    TexFile **textures;         /* one file for each bank */
    PgluMaterial *materials;
    unsigned short *image;      /* reflection image, 256x256 in 16 bits */
    int address;                /* GS memory of its own; negative for the transient buffers */
    int imageAddress;
    int upload;                 /* cleared when the textures are in GS memory already */

    MaterialCallback();
    MaterialCallback(TexFile **sets, PgluMaterial *table, void *pixels);
    virtual ~MaterialCallback();
    virtual void onMaterial(int id);

    void uploadReflectionImage();
    void selectBank();
    void initialize();
    void resetSelection();
    void releaseReflectionImage();
    void setTextures(TexFile **sets);
    void setTextureAddress(int newAddress);
    void allocateTextureMemory(int size);
    void freeTextureMemory();
    void setMaterials(PgluMaterial *table);
    void setReflectionImage(void *pixels);
    void setReflectionAddress(int newAddress);
    void bind();
    void disableUpload();

    static void dispatch(int id);
    static void selectReflectionTexture();
    static void setCurrentBank(int newBank);
};

extern MaterialCallback *g_activeMaterialCallback;
extern int g_materialTextureBank;

#endif
