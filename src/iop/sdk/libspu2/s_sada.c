#include "libspu2_internal.h"

void SpuSetAutoDMAAttr(short vol_l, short vol_r, short dry_on, short effect_on)
{
    *(volatile unsigned short *)0xbf90076c = vol_l;
    *(volatile unsigned short *)0xbf90076e = vol_r;

    if (dry_on == SPU_ON) {
        *(volatile unsigned short *)0xbf900198 |= 0x00c0;
    } else {
        *(volatile unsigned short *)0xbf900198 &= ~0x00c0;
    }

    if (effect_on == SPU_ON) {
        *(volatile unsigned short *)0xbf900198 |= 0x0030;
    } else {
        *(volatile unsigned short *)0xbf900198 &= ~0x0030;
    }
}

void SpuSetSerialInAttr(short dry_on, short effect_on)
{
    if (dry_on == SPU_ON) {
        *(volatile unsigned short *)0xbf900598 |= 0x000c;
    } else {
        *(volatile unsigned short *)0xbf900598 &= ~0x000c;
    }

    if (effect_on == SPU_ON) {
        *(volatile unsigned short *)0xbf900598 |= 0x0003;
    } else {
        *(volatile unsigned short *)0xbf900598 &= ~0x0003;
    }
}
