#include "iop/libspu2.h"

typedef struct {
    unsigned long addr;
    unsigned long size;
} SPU_MALLOC;

extern long _spu_rev_reserve_wa;
extern unsigned long _spu_rev_offsetaddr;
extern long _spu_AllocBlockNum;
extern SPU_MALLOC *_spu_memList;
extern long _spu_gcSPU(void);

static long getNeedBlock(long addr, long size, unsigned long m_addr, long avail_size);

long SpuMallocWithStartAddr(unsigned long addr, long size)
{
    long i;
    long found;
    long end_idx;
    long free_blocks;
    long need;
    long b_addr;
    long b_size;
    unsigned long b_flag;
    long r_size;
    long ret;
    long a;

    if (!_spu_rev_reserve_wa) {
        r_size = 0;
    } else {
        r_size = 0x200000 - _spu_rev_offsetaddr;
    }

    size >>= 1;
    a = (long)addr >> 1;
    a <<= 1;
    size <<= 1;

    if (a < 0x5010 || a + size > (long)(0x200000 - r_size)) {
        return -1;
    }

    _spu_gcSPU();

    end_idx = _spu_AllocBlockNum;
    for (i = 0; i < _spu_AllocBlockNum; i++) {
        if (_spu_memList[i].addr & 0x40000000) {
            end_idx = i;
            break;
        }
    }

    found = -1;
    free_blocks = _spu_AllocBlockNum - end_idx;
    for (i = 0; i < _spu_AllocBlockNum; i++) {
        long avail;
        unsigned long raw_addr;

        b_size = _spu_memList[i].size;
        raw_addr = _spu_memList[i].addr;
        b_addr = raw_addr & 0x0fffffff;
        avail = b_size;
        if (b_addr < a) {
            avail -= a - b_addr;
        }
        if (avail >= size) {
            b_flag = raw_addr & 0xf0000000;
            if (b_flag != 0) {
                need = getNeedBlock(a, size, raw_addr, avail);
                if (need <= free_blocks) {
                    found = i;
                    break;
                }
            }
        }
    }

    if (found < 0) {
        ret = -1;
    } else if (need == 0) {
        _spu_memList[found].addr &= 0x0fffffff;
        ret = _spu_memList[found].addr;
    } else {
        for (i = end_idx; i > found; i--) {
            if (i + need <= _spu_AllocBlockNum) {
                _spu_memList[i + need].addr = _spu_memList[i].addr;
                _spu_memList[i + need].size = _spu_memList[i].size;
            }
        }
        if (b_addr < a) {
            long diff = a - b_addr;
            _spu_memList[found].addr = b_addr | 0x80000000;
            _spu_memList[found].size = diff;
            _spu_memList[found + 1].addr = a;
            _spu_memList[found + 1].size = size;
            if (need == 2) {
                _spu_memList[found + 2].addr = (a + size) | b_flag;
                _spu_memList[found + 2].size = b_size - diff - size;
            }
            ret = a;
        } else {
            _spu_memList[found].addr = b_addr;
            _spu_memList[found].size = size;
            _spu_memList[found + 1].addr = (b_addr + size) | b_flag;
            _spu_memList[found + 1].size = b_size - size;
            ret = b_addr;
        }
    }

    return ret;
}

static long getNeedBlock(long addr, long size, unsigned long m_addr, long avail_size)
{
    long is_end = 0;
    long ret = 0;

    if (m_addr & 0x40000000) {
        is_end = 1;
    }
    m_addr &= 0x0fffffff;

    if ((long)m_addr < addr) {
        if (size != avail_size) {
            return 2;
        }
        if (!is_end) {
            return 1;
        }
        return 2;
    } else {
        if (size == avail_size) {
            ret = is_end;
        } else {
            return 1;
        }
    }

    return ret;
}
