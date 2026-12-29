#include "libsnd2_internal.h"

void SsSetVoiceMask(unsigned long s_voice)
{
    _snd_vmask = s_voice;
}

unsigned long SsGetVoiceMask(void)
{
    return _snd_vmask;
}
