#include "libsnd2_internal.h"

short gPitchCorrect = 0;

void SsInit(void)
{
    SpuInit();
    _SsInit();
}

void SsPitchCorrect(short pitchCorrect)
{
    gPitchCorrect = pitchCorrect;
}
