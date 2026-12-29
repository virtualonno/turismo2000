#include "libspu2_internal.h"

void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr)
{
    SpuSetVoiceAttr(attr);
    SpuSetKey(SPU_ON, attr->voice);
}
