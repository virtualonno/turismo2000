#ifndef GAME_FONT_H
#define GAME_FONT_H

#include "pglu.h"

/* "font.dat": one texture file and the glyph tables of the sizes it holds. */
enum { FONT_SIZE_COUNT = 5 };

struct FontFile {
    char *base;                 /* address the stored pointers are relative to */
    struct TexFile *texture;
    struct PgluFont *glyphs[FONT_SIZE_COUNT];
};

struct GameFont {
    struct FontFile *file;
    unsigned int textureBase;
    int current;

#ifdef __cplusplus
    GameFont();
    void select(int index)
    {
        current = index;
        pgluSelectFont(file->glyphs[index],
                       (const unsigned long *)&file->texture->textures[index]);
    }
#endif
};

extern struct GameFont g_gameFont;

#ifdef __cplusplus
extern "C" void loadGameFont(GameFont *font);
#endif

#endif
