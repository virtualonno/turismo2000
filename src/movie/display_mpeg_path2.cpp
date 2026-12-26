#include "ee_hw_regs.h"
#include "movie_player.h"

/* Set by start(): from then on the menu may take pictures. */
static int g_movieTextureStarted = 0;

int displayMpegPath2::init(int, int, int, int, int, int, int, int)
{
    g_movieTextureStarted = 0;
    return 0;
}

int displayMpegPath2::fini()
{
    g_movieTextureStarted = 0;
    return 0;
}

int displayMpegPath2::makeTag(void *, unsigned int, void *, unsigned int, int)
{
    return 0;
}

unsigned int *displayMpegPath2::getPicture()
{
    unsigned int address =
        g_movieTextureStarted ? EE_PHYSICAL(voBufGetOutputData(&g_mpegVoBuf)) : 0;
    wakeDecoderThread();
    return (unsigned int *)address;
}

void displayMpegPath2::releasePicture()
{
    if (g_movieTextureStarted)
        voBufDecCount(&g_mpegVoBuf);
}

void displayMpegPath2::clear(unsigned int)
{
}

void displayMpegPath2::start(int)
{
    g_movieTextureStarted = 1;
}

void displayMpegPath2::stop()
{
}
