#include "libspu2_internal.h"

unsigned long SpuSetReverbVoice(long on_off, unsigned long voice_bit)
{
    _SpuSetAnyVoice(on_off, voice_bit, 198, 199);
    return _SpuSetAnyVoice(on_off, voice_bit, 202, 203);
}
