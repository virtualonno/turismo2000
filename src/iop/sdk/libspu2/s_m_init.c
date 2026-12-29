#include "libspu2_internal.h"

long SpuInitMalloc(long num, char *top)
{
    if (num > 0) {
        _spu_memList = (unsigned char *)top;
        _spu_AllocLastNum = 0;
        ((SPU_MALLOC *)top)->addr = 0x40005010;
        _spu_AllocBlockNum = num;
        ((SPU_MALLOC *)top)->size = 0x1faff0;
        return num;
    } else {
        return 0;
    }
}
