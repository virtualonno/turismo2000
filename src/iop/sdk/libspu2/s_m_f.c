#include "libspu2_internal.h"

void SpuFree(unsigned long addr)
{
    long i;

    for (i = 0; i < (long)_spu_AllocBlockNum; i++) {
        if (((SPU_MALLOC *)_spu_memList)[i].addr & 0x40000000) {
            break;
        }
        if (((SPU_MALLOC *)_spu_memList)[i].addr == addr) {
            ((SPU_MALLOC *)_spu_memList)[i].addr = addr | 0x80000000;
            break;
        }
    }
    _spu_gcSPU();
}
