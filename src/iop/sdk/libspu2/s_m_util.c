#include "libspu2_internal.h"

#define SPU_MALLOC_FREE 0x80000000
#define SPU_MALLOC_LAST 0x40000000
#define SPU_MALLOC_MASK 0x0fffffff

long _SpuIsInAllocateArea(unsigned long addr)
{
    long i;

    if (_spu_memList == NULL) {
        return 0;
    }

    for (i = 0; ; i++) {
        if (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_FREE) {
            continue;
        }
        if (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_LAST) {
            break;
        }
        if ((((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_MASK) >= addr) {
            return 1;
        }
        if (addr < (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_MASK) +
                   ((SPU_MALLOC *)_spu_memList)[i].size) {
            return 1;
        }
    }

    return 0;
}

long _SpuIsInAllocateArea_(unsigned long addr)
{
    return _SpuIsInAllocateArea(addr);
}
