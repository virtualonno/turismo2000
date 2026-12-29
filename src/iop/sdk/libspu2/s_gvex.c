#include "libspu2_internal.h"

void SpuGetVoiceEnvelope(int vNum, short *envx)
{
    *envx = _spu_RXX[(_spu_core << 9) + ((vNum & 0x1f) << 3) + 5];
}
