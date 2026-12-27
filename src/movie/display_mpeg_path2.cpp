/* Supplies the menu-facing MPEG display path, exposing decoded pictures as textures. */
#include "ee_hw_regs.h"
#include "movie_player.h"

/* Set by start(): from then on the menu may take pictures. */
static int g_movieTextureStarted = 0;

/* Resets the menu picture gate before playback begins. */
int displayMpegPath2::init(int, int, int, int, int, int, int, int)
{
    g_movieTextureStarted = 0;
    return 0;
}

/* Closes the menu picture gate after playback ends. */
int displayMpegPath2::fini()
{
    g_movieTextureStarted = 0;
    return 0;
}

/* Supplies no display DMA tags because the menu uploads pictures itself. */
int displayMpegPath2::makeTag(void *, unsigned int, void *, unsigned int, int)
{
    return 0;
}

/* Returns the current decoded picture through the physical alias and wakes the decoder. */
unsigned int *displayMpegPath2::getPicture()
{
    unsigned int address =
        g_movieTextureStarted ? EE_PHYSICAL(voBufGetOutputData(&g_mpegVoBuf)) : 0;
    wakeDecoderThread();
    return (unsigned int *)address;
}

/* Releases the menu's reference to the current decoded picture. */
void displayMpegPath2::releasePicture()
{
    if (g_movieTextureStarted)
        voBufDecCount(&g_mpegVoBuf);
}

/* Leaves clearing to the menu texture path. */
void displayMpegPath2::clear(unsigned int)
{
}

/* Enables menu picture acquisition after the decoder has filled its ring. */
void displayMpegPath2::start(int)
{
    g_movieTextureStarted = 1;
}

/* Stops menu picture acquisition; the next init resets the gate. */
void displayMpegPath2::stop()
{
}
