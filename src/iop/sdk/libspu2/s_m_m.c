#include "iop/libspu2.h"

typedef struct {
    unsigned long addr;
    unsigned long size;
} SPU_MALLOC;

extern long _spu_rev_reserve_wa;
extern unsigned long _spu_rev_offsetaddr;
extern long _spu_AllocBlockNum;
extern long _spu_AllocLastNum;
extern SPU_MALLOC *_spu_memList;
extern long _spu_gcSPU(void);

long SpuMalloc(long size)
{
    long i;
    long found;
    unsigned long r_size;

    i = 0;
    found = -1;
    if (!_spu_rev_reserve_wa) {
        r_size = 0;
    } else {
        r_size = 0x200000 - _spu_rev_offsetaddr;
    }

    size >>= 1;
    size <<= 1;

    if (_spu_memList[0].addr & 0x40000000) {
        found = 0;
    } else {
        _spu_gcSPU();
        for (; i < _spu_AllocBlockNum; i++) {
            if ((_spu_memList[i].addr & 0x40000000) ||
                ((_spu_memList[i].addr & 0x80000000) && _spu_memList[i].size >= (unsigned long)size)) {
                found = i;
                break;
            }
        }
    }

    if (found == -1) {
        return -1;
    }

    if (_spu_memList[found].addr & 0x40000000) {
        long next;
        if (found >= _spu_AllocBlockNum) {
            return -1;
        }
        if (_spu_memList[found].size - r_size < (unsigned long)size) {
            return -1;
        }
        next = found + 1;
        _spu_AllocLastNum = next;
        _spu_memList[next].addr =
            ((_spu_memList[found].addr & 0x0fffffff) + size) | 0x40000000;
        _spu_memList[next].size = _spu_memList[found].size - size;
        _spu_memList[found].size = size;
        _spu_memList[found].addr &= 0x0fffffff;
        _spu_gcSPU();
        return _spu_memList[found].addr;
    } else {
        unsigned long f_size = _spu_memList[found].size;
        if ((unsigned long)size < f_size) {
            if (_spu_AllocLastNum < _spu_AllocBlockNum) {
                long last = _spu_AllocLastNum;
                unsigned long new_addr = _spu_memList[found].addr + size;
                unsigned long end_addr = _spu_memList[last].addr;
                unsigned long end_size = _spu_memList[last].size;
                _spu_memList[last].addr = new_addr | 0x80000000;
                _spu_memList[last].size = f_size - size;
                _spu_AllocLastNum = last + 1;
                _spu_memList[last + 1].addr = end_addr;
                _spu_memList[last + 1].size = end_size;
            }
        }
        _spu_memList[found].size = size;
        _spu_memList[found].addr &= 0x0fffffff;
        _spu_gcSPU();
        return _spu_memList[found].addr;
    }
}
