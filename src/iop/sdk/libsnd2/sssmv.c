#include "libsnd2_internal.h"

void SsSetMVol(short voll, short volr)
{
    SpuCommonAttr attr;

    attr.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
    attr.mvol.left = voll * 129;
    attr.mvol.right = volr * 129;
    SpuSetCommonAttr(&attr);
}
