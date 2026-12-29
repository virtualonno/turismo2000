#define _SsUtBuildADSR _SsUtBuildADSR_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsUtBuildADSR

void _SsUtResolveADSR(unsigned short adsr1, unsigned short adsr2, unsigned short *regs)
{
    regs[5] = adsr1 & 0x8000;
    regs[6] = adsr2 & 0x8000;
    regs[8] = adsr2 & 0x4000;
    regs[7] = adsr2 & 0x0020;
    regs[0] = (adsr1 >> 8) & 0x7f;
    regs[1] = (adsr1 >> 4) & 0x0f;
    regs[2] = adsr1 & 0x0f;
    regs[3] = (adsr2 >> 6) & 0x7f;
    regs[4] = adsr2 & 0x1f;
}

void _SsUtBuildADSR(short *regs, unsigned short *adsr1, unsigned short *adsr2)
{
    unsigned short reg1;
    unsigned short reg2;

    if (regs[5] != 0) {
        reg1 = 0x8000;
    } else {
        reg1 = 0;
    }
    if (regs[6] != 0) {
        reg2 = 0x8000;
    } else {
        reg2 = 0;
    }
    if (regs[8] != 0) {
        reg2 |= 0x4000;
    }
    if (regs[7] != 0) {
        reg2 |= 0x0020;
    }
    reg1 |= (regs[0] << 8) & 0x7f00;
    reg1 |= (regs[1] << 4) & 0x00f0;
    reg1 |= regs[2] & 0x000f;
    reg2 |= (regs[3] << 6) & 0x1fc0;
    reg2 |= regs[4] & 0x001f;
    *adsr1 = reg1;
    *adsr2 = reg2;
}
