#include "libsnd2_internal.h"

short SsVabTransCompleted(short immediateFlag)
{
    return SpuIsTransferCompleted(immediateFlag);
}
