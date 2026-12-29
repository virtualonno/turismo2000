#include "libspu2_internal.h"

unsigned long _SpuGetAnyVoice(int reg_lo, int reg_hi)
{
    return ((unsigned long)(_spu_RXX[(_spu_core << 9) + reg_hi] & 0xff) << 16) |
           (unsigned long)_spu_RXX[(_spu_core << 9) + reg_lo];
}
