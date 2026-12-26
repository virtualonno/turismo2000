#include "ee_hw_regs.h"
#include "movie_player.h"
#include "type_info.h"

/* Set by start(): from then on the menu may take pictures. */
extern int g_movieTextureStarted;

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

extern "C" int *getDisplayMpegPath2TypeInfo()
{
    if (!g_displayMpegPathTwoTypeInfo[0]) {
        getDisplayMpegTypeInfo();
        __rtti_si(g_displayMpegPathTwoTypeInfo, "16displayMpegPath2",
                  (const std::type_info *)__ti11displayMpeg);
    }
    return g_displayMpegPathTwoTypeInfo;
}

extern "C" int *getDisplayMpegPath2BaseTypeInfo()
{
    if (!__ti11displayMpeg[0])
        __rtti_user(__ti11displayMpeg, "11displayMpeg");
    return __ti11displayMpeg;
}
