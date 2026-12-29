#include "libspu2_internal.h"

#define SPU_MALLOC_FREE  0x80000000
#define SPU_MALLOC_LAST  0x40000000
#define SPU_MALLOC_EMPTY 0x2fffffff
#define SPU_MALLOC_MASK  0x0fffffff

long _spu_gcSPU(void)
{
    long i, j;

    for (i = 0; i <= (long)_spu_AllocLastNum; ) {
        if (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_FREE) {
            j = i + 1;
            while (1) {
                if (((SPU_MALLOC *)_spu_memList)[j].addr == SPU_MALLOC_EMPTY) {
                    j++;
                    continue;
                }
                break;
            }
            if ((((SPU_MALLOC *)_spu_memList)[j].addr & SPU_MALLOC_FREE) &&
                ((((SPU_MALLOC *)_spu_memList)[j].addr & SPU_MALLOC_MASK) ==
                 (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_MASK) +
                 ((SPU_MALLOC *)_spu_memList)[i].size)) {
                ((SPU_MALLOC *)_spu_memList)[j].addr = SPU_MALLOC_EMPTY;
                ((SPU_MALLOC *)_spu_memList)[i].size += ((SPU_MALLOC *)_spu_memList)[j].size;
                continue;
            }
        }
        i++;
    }

    for (i = 0; i <= (long)_spu_AllocLastNum; i++) {
        if (((SPU_MALLOC *)_spu_memList)[i].size == 0) {
            ((SPU_MALLOC *)_spu_memList)[i].addr = SPU_MALLOC_EMPTY;
        }
    }

    for (i = 0; i <= (long)_spu_AllocLastNum; i++) {
        if (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_LAST) {
            break;
        }
        for (j = i + 1; j <= (long)_spu_AllocLastNum; j++) {
            if (((SPU_MALLOC *)_spu_memList)[j].addr & SPU_MALLOC_LAST) {
                break;
            }
            if ((((SPU_MALLOC *)_spu_memList)[j].addr & SPU_MALLOC_MASK) <
                (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_MASK)) {
                unsigned long addr = ((SPU_MALLOC *)_spu_memList)[i].addr;
                unsigned long size = ((SPU_MALLOC *)_spu_memList)[i].size;
                ((SPU_MALLOC *)_spu_memList)[i].addr = ((SPU_MALLOC *)_spu_memList)[j].addr;
                ((SPU_MALLOC *)_spu_memList)[i].size = ((SPU_MALLOC *)_spu_memList)[j].size;
                ((SPU_MALLOC *)_spu_memList)[j].addr = addr;
                ((SPU_MALLOC *)_spu_memList)[j].size = size;
            }
        }
    }

    for (i = 0; i <= (long)_spu_AllocLastNum; i++) {
        if (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_LAST) {
            break;
        }
        if (((SPU_MALLOC *)_spu_memList)[i].addr == SPU_MALLOC_EMPTY) {
            ((SPU_MALLOC *)_spu_memList)[i].addr = ((SPU_MALLOC *)_spu_memList)[_spu_AllocLastNum].addr;
            ((SPU_MALLOC *)_spu_memList)[i].size = ((SPU_MALLOC *)_spu_memList)[_spu_AllocLastNum].size;
            _spu_AllocLastNum = i;
            break;
        }
    }

    for (i = (long)_spu_AllocLastNum - 1; i >= 0; i--) {
        if (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_FREE) {
            ((SPU_MALLOC *)_spu_memList)[i].addr =
                (((SPU_MALLOC *)_spu_memList)[i].addr & SPU_MALLOC_MASK) | SPU_MALLOC_LAST;
            ((SPU_MALLOC *)_spu_memList)[i].size += ((SPU_MALLOC *)_spu_memList)[_spu_AllocLastNum].size;
            _spu_AllocLastNum = i;
        } else {
            break;
        }
    }
}
