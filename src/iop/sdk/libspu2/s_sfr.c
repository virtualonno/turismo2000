#include "libspu2_internal.h"

void SpuStopFreeRun(void)
{
    static unsigned char _spu_dummy[16] = {
        7, 7, 7, 7, 7, 7, 7, 7,
        7, 7, 7, 7, 7, 7, 7, 7,
    };
    volatile int i;
    unsigned short *src = (unsigned short *)_spu_dummy;
    volatile unsigned short *p0 = (volatile unsigned short *)0xbf900000;
    volatile unsigned short *p1 = (volatile unsigned short *)0xbf900400;
    volatile unsigned short *addr0 = (volatile unsigned short *)0xbf9001c0;
    volatile unsigned short *addr1 = (volatile unsigned short *)0xbf9005c0;
    unsigned short tmp;

    *(volatile unsigned short *)0xbf9001a8 = 0;
    *(volatile unsigned short *)0xbf9001aa = 0x2800;

    for (i = 0; i < 16; i++) {
        *(volatile unsigned short *)0xbf9001ac = *src++;
    }

    tmp = *(volatile unsigned short *)0xbf90019a;
    *(volatile unsigned short *)0xbf90019a = (tmp & ~0x30) | 0x10;
    while (*(volatile unsigned short *)0xbf900344 & 0x400)
        ;
    tmp = *(volatile unsigned short *)0xbf90019a;
    *(volatile unsigned short *)0xbf90019a = tmp & ~0x30;

    for (i = 0; i < 24; i++) {
        *p0++ = *p1++ = 0;
        *p0++ = *p1++ = 0;
        *p0++ = *p1++ = 0x3fff;
        *p0++ = *p1++ = 0;
        *p0 = *p1 = 0;
        p0 += 4;
        p1 += 4;
        *addr0++ = *addr1++ = 0;
        *addr0 = *addr1 = 0x2800;
        addr0 += 5;
        addr1 += 5;
    }

    *(volatile unsigned short *)0xbf9001a0 = *(volatile unsigned short *)0xbf9005a0 = 0xffff;
    *(volatile unsigned short *)0xbf9001a2 = *(volatile unsigned short *)0xbf9005a2 = 0x00ff;
    for (i = 0; i < 3124; i++)
        ;

    *(volatile unsigned short *)0xbf9001a4 = *(volatile unsigned short *)0xbf9005a4 = 0xffff;
    *(volatile unsigned short *)0xbf9001a6 = *(volatile unsigned short *)0xbf9005a6 = 0x00ff;
    for (i = 0; i < 3124; i++)
        ;

    *(volatile unsigned short *)0xbf900340 = *(volatile unsigned short *)0xbf900342 = 0;
}
