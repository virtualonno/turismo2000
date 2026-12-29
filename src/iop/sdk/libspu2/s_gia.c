#include "libspu2_internal.h"

unsigned long SpuGetIRQAddr(void)
{
    return _spu_MGFgetRXX2(206);
}

unsigned long SpuGetNextAddr(int vNum)
{
    return _spu_MGFgetRXX2(vNum * 6 + 228);
}
