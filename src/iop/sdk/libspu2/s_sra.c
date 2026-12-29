#include "iop/libspu2.h"

typedef struct {
    unsigned long mask;
    unsigned short regs[32];
} SpuReverbReg;

extern volatile unsigned short *_spu_RXX;
extern unsigned long _spu_core;
extern void _spu_MGFsetRXX2(long offset, unsigned long val);

void _spu_setReverbAttr(SpuReverbReg *attr)
{
    unsigned long mask = attr->mask;
    unsigned long all = (mask == 0);

    if (all || (mask & (1UL << 0))) {
        _spu_MGFsetRXX2(370, attr->regs[0]);
    }
    if (all || (mask & (1UL << 1))) {
        _spu_MGFsetRXX2(372, attr->regs[1]);
    }
    if (all || (mask & (1UL << 2))) {
        _spu_RXX[_spu_core * 20 + 0x3ba] = attr->regs[2];
    }
    if (all || (mask & (1UL << 3))) {
        _spu_RXX[_spu_core * 20 + 0x3bb] = attr->regs[3];
    }
    if (all || (mask & (1UL << 4))) {
        _spu_RXX[_spu_core * 20 + 0x3bc] = attr->regs[4];
    }
    if (all || (mask & (1UL << 5))) {
        _spu_RXX[_spu_core * 20 + 0x3bd] = attr->regs[5];
    }
    if (all || (mask & (1UL << 6))) {
        _spu_RXX[_spu_core * 20 + 0x3be] = attr->regs[6];
    }
    if (all || (mask & (1UL << 7))) {
        _spu_RXX[_spu_core * 20 + 0x3bf] = attr->regs[7];
    }
    if (all || (mask & (1UL << 8))) {
        _spu_RXX[_spu_core * 20 + 0x3c0] = attr->regs[8];
    }
    if (all || (mask & (1UL << 9))) {
        _spu_RXX[_spu_core * 20 + 0x3c1] = attr->regs[9];
    }
    if (all || (mask & (1UL << 10))) {
        _spu_MGFsetRXX2(374, attr->regs[10]);
    }
    if (all || (mask & (1UL << 11))) {
        _spu_MGFsetRXX2(376, attr->regs[11]);
    }
    if (all || (mask & (1UL << 12))) {
        _spu_MGFsetRXX2(378, attr->regs[12]);
    }
    if (all || (mask & (1UL << 13))) {
        _spu_MGFsetRXX2(380, attr->regs[13]);
    }
    if (all || (mask & (1UL << 14))) {
        _spu_MGFsetRXX2(382, attr->regs[14]);
    }
    if (all || (mask & (1UL << 15))) {
        _spu_MGFsetRXX2(384, attr->regs[15]);
    }
    if (all || (mask & (1UL << 16))) {
        _spu_MGFsetRXX2(386, attr->regs[16]);
    }
    if (all || (mask & (1UL << 17))) {
        _spu_MGFsetRXX2(388, attr->regs[17]);
    }
    if (all || (mask & (1UL << 18))) {
        _spu_MGFsetRXX2(390, attr->regs[18]);
    }
    if (all || (mask & (1UL << 19))) {
        _spu_MGFsetRXX2(392, attr->regs[19]);
    }
    if (all || (mask & (1UL << 20))) {
        _spu_MGFsetRXX2(394, attr->regs[20]);
    }
    if (all || (mask & (1UL << 21))) {
        _spu_MGFsetRXX2(396, attr->regs[21]);
    }
    if (all || (mask & (1UL << 22))) {
        _spu_MGFsetRXX2(398, attr->regs[22]);
    }
    if (all || (mask & (1UL << 23))) {
        _spu_MGFsetRXX2(400, attr->regs[23]);
    }
    if (all || (mask & (1UL << 24))) {
        _spu_MGFsetRXX2(402, attr->regs[24]);
    }
    if (all || (mask & (1UL << 25))) {
        _spu_MGFsetRXX2(404, attr->regs[25]);
    }
    if (all || (mask & (1UL << 26))) {
        _spu_MGFsetRXX2(406, attr->regs[26]);
    }
    if (all || (mask & (1UL << 27))) {
        _spu_MGFsetRXX2(408, attr->regs[27]);
    }
    if (all || (mask & (1UL << 28))) {
        _spu_MGFsetRXX2(410, attr->regs[28]);
    }
    if (all || (mask & (1UL << 29))) {
        _spu_MGFsetRXX2(412, attr->regs[29]);
    }
    if (all || (mask & (1UL << 30))) {
        _spu_RXX[_spu_core * 20 + 0x3c2] = attr->regs[30];
    }
    if (all || (mask & (1UL << 31))) {
        _spu_RXX[_spu_core * 20 + 0x3c3] = attr->regs[31];
    }
}
