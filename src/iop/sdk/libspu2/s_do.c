#include "libspu2_internal.h"

void SpuSetDigitalOut(int mode)
{
    unsigned short reg0;
    unsigned short reg6;

    reg0 = *(volatile unsigned short *)0xbf9007c0;
    reg6 = *(volatile unsigned short *)0xbf9007c6;

    switch (mode & 0x0f) {
    case SPU_SPDIF_OUT_PCM:
        reg6 &= ~0x0002;
        reg0 = (reg0 & ~0x0108) | 0x0020;
        break;
    case SPU_SPDIF_OUT_BITSTREAM:
        reg6 |= 0x0002;
        reg0 = (reg0 & ~0x0028) | 0x0100;
        break;
    case 3:
        reg0 = (reg0 & ~0x0120) | 0x0008;
        break;
    case SPU_SPDIF_OUT_OFF:
        reg0 &= ~0x0128;
        break;
    default:
        break;
    }

    switch (mode & 0xf0) {
    case SPU_SPDIF_COPY_PROHIBIT:
        reg6 |= 0x8000;
        break;
    default:
        reg6 &= ~0x8000;
        break;
    }

    if ((mode & 0xf00) == SPU_SPDIF_MEDIA_DVD) {
        *(volatile unsigned short *)0xbf9007c8 = 0x0200;
        reg6 |= 0x1800;
    } else if ((mode & 0xf00) == 0x400) {
        *(volatile unsigned short *)0xbf9007c8 = 0x0000;
        reg6 &= ~0x1800;
    } else {
        *(volatile unsigned short *)0xbf9007c8 = 0x0200;
        reg6 = (reg6 & ~0x1000) | 0x0800;
    }

    *(volatile unsigned short *)0xbf9007c0 = reg0;
    *(volatile unsigned short *)0xbf9007c6 = reg6;
}
