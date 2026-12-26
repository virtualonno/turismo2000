#ifndef PGLU_TEXTURE_H
#define PGLU_TEXTURE_H

/* GS memory is addressed in 32-bit words here. A block is 64 words, the unit of
   the TBP and CBP register fields. */

/* One upload of a texture file; its pixels follow the record. */
struct TexImage {
    unsigned int next;                  /* bytes to the next record, 0 at the end */
    unsigned short base;                /* first block */
    unsigned char width, format;
    unsigned int unused8;
    unsigned short w, h;
};

/* The GS registers that select one texture of the file. */
struct Texture {
    unsigned long tbp:14, tbw:6, psm:6, tw:4, th:4, tcc:1, tfx:2;
    unsigned long cbp:14, cpsm:4, csm:1, csa:5, cld:3;
    unsigned long tex1, miptbp1, miptbp2, clamp;
};

enum { TEX_FILE_MAGIC = 0x78655455 };   /* "UTex" */

struct TexFile {
    unsigned int magic;                 /* TEX_FILE_MAGIC */
    struct TexFile *base;               /* address the stored pointers are relative to */
    unsigned short block, blockCount;   /* where in GS memory the file is, and its size */
    unsigned short count;
    unsigned int unused16;
    struct TexImage *images;
    struct Texture textures[1];
};

struct PgluMaterial {
    float ambient[4], diffuse[4], specular[4], emission[4];
    float shininess;
    float *highlightTable;      /* optional; without one the exponent is used */
    float highlightScale;       /* index of the table's last entry */
    int exponent;               /* shininess in the form pglEncodeLightExponent gives */
};

#endif
