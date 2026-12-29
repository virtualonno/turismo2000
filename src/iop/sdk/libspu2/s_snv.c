#include "libspu2_internal.h"

unsigned long SpuSetNoiseVoice(long on_off, unsigned long voice_bit)
{
    return _SpuSetAnyVoice(on_off, voice_bit, 194, 195);
}
