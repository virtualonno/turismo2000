#include "libspu2_internal.h"

long SpuGetKeyStatus(unsigned long voice_bit)
{
    int i;
    int v = -1;
    unsigned short envx;

    for (i = 0; i < 24; i++) {
        if (voice_bit & (1 << i)) {
            v = i;
            break;
        }
    }

    if (v == -1) {
        return -1;
    }

    envx = _spu_RXX[(v << 3) + (_spu_core << 9) + 5];
    if (_spu_keystat[_spu_core] & (1 << v)) {
        if (envx) {
            return SPU_ON;
        } else {
            return SPU_ON_ENV_OFF;
        }
    } else {
        if (envx) {
            return SPU_OFF_ENV_ON;
        } else {
            return SPU_OFF;
        }
    }
}
