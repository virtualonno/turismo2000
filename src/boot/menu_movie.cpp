#include "menu_movie.h"
#include "pgl.h"
#define __EMBEDDED_CXX__
#include <new>

void MenuMovie::open(const char *name, int newWidth, int newHeight, int audio, int newRepeat)
{
    active = 0;
    picture = 0;
    lastPicture = 0;
    tick = 0;
    player = new tmpMpeg;
    player->init(name, audio, 9);
    player->setMode(tmpMpeg::Background);
    repeat = newRepeat;
    pictureWidth = newWidth;
    pictureHeight = newHeight;
    for (textureWidth = 1; textureWidth < 1024 && textureWidth < pictureWidth; textureWidth <<= 1)
        ;
    for (textureHeight = 1; textureHeight < 1024 && textureHeight < pictureHeight;
         textureHeight <<= 1)
        ;
}

/* The decoder leaves a picture as macroblocks of 16 x 16 pixels, one column of 30 after
   the other. */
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

void MenuMovie::releaseTexture()
{
    release();
    active = 0;
}

extern "C" void destroyMenuMovie()
{
    g_menuMovie.~MenuMovie();
}

extern "C" void constructMenuMovie()
{
    new (&g_menuMovie) MenuMovie;
}
