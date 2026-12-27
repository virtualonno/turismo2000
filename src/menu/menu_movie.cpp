/* Menu MPEG playback state and decoded-frame texture upload. */
#include "menu_movie.h"
#include "pgl.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

/* Creates the background player and computes power-of-two texture dimensions. */
void MenuMovie::open(const char *name, int width, int height, int audio, int repeat)
{
    active = 0;
    picture = 0;
    lastPicture = 0;
    tick = 0;
    player = new tmpMpeg;
    player->init(name, audio, 9);
    player->setMode(tmpMpeg::Background);
    this->repeat = repeat;
    pictureWidth = width;
    pictureHeight = height;
    for (textureWidth = 1; textureWidth < 1024 && textureWidth < pictureWidth; textureWidth <<= 1)
        ;
    for (textureHeight = 1; textureHeight < 1024 && textureHeight < pictureHeight;
         textureHeight <<= 1)
        ;
}

/* Uploads the decoder's 16x16 macroblock columns into the menu texture. */
void MenuMovie::upload()
{
    setSize(pictureWidth, pictureHeight);
    setFormat(PGL_PSMCT32);
    allocate();
    active = 1;
    unsigned char *block = (unsigned char *)lastPicture;
    for (int x = 0; x < 45; x++) {
        for (int y = 0; y < 30; y++) {
            if (x * 16 < pictureWidth && y * 16 < pictureHeight) {
                pglWritePixels(base, format, width, x * 16, y * 16, 16, 16, block);
                pglRequestTextureFlush();
            }
            block += 16 * 16 * 4;
        }
    }
    bindTexture();
}

/* Releases the uploaded texture and marks the movie inactive. */
void MenuMovie::releaseTexture()
{
    release();
    active = 0;
}

MenuMovie g_menuMovie __attribute__((aligned(8)));
