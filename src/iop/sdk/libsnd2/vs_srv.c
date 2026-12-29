#include "libsnd2_internal.h"

char SsSetReservedVoice(char voices)
{
    if (voices < 1 || voices > 24) {
        return -1;
    }

    _SsVmMaxVoice = voices;
    return voices;
}
