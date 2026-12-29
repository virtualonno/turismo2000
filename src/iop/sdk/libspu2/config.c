#include "libspu2_internal.h"

void _spu2_config_iop(void)
{
    *(volatile unsigned long *)0xbf801404 = 0xbf900000;
    *(volatile unsigned long *)0xbf80140c = 0xbf900800;
    *(volatile unsigned long *)0xbf8010f0 |= 0x00080000;
    *(volatile unsigned long *)0xbf801570 |= 0x00000008;
    *(volatile unsigned long *)0xbf801014 = 0x200b31e1;
    *(volatile unsigned long *)0xbf801414 = 0x200b31e1;
}

static void _spu2_config_SPDIF(int mode)
{
    *(volatile unsigned short *)0xbf9007c6 = 0x0900;
    *(volatile unsigned short *)0xbf9007c8 = 0x0200;
    if (mode != 0) {
        *(volatile unsigned short *)0xbf9007c8 = 0x0000;
    }
    *(volatile unsigned short *)0xbf9007ca = 0x0008;
}

void _spu2_config_initialize(void)
{
    _spu2_config_iop();
    _spu2_config_SPDIF(0);
}

void _spu2_config_initialize_typically(void)
{
    *(volatile unsigned short *)0xbf9007c0 = 0xc032;
    *(volatile unsigned short *)0xbf90019a = 0xc000;
    *(volatile unsigned short *)0xbf90059a = 0xc001;

    *(volatile unsigned short *)0xbf900188 = 0xffff;
    *(volatile unsigned short *)0xbf90018a = 0x00ff;
    *(volatile unsigned short *)0xbf900190 = 0xffff;
    *(volatile unsigned short *)0xbf900192 = 0x00ff;
    *(volatile unsigned short *)0xbf90018c = 0xffff;
    *(volatile unsigned short *)0xbf90018e = 0x00ff;
    *(volatile unsigned short *)0xbf900194 = 0xffff;
    *(volatile unsigned short *)0xbf900196 = 0x00ff;

    *(volatile unsigned short *)0xbf900588 = 0xffff;
    *(volatile unsigned short *)0xbf90058a = 0x00ff;
    *(volatile unsigned short *)0xbf900590 = 0xffff;
    *(volatile unsigned short *)0xbf900592 = 0x00ff;
    *(volatile unsigned short *)0xbf90058c = 0xffff;
    *(volatile unsigned short *)0xbf90058e = 0x00ff;
    *(volatile unsigned short *)0xbf900594 = 0xffff;
    *(volatile unsigned short *)0xbf900596 = 0x00ff;

    *(volatile unsigned short *)0xbf900198 = 0x0fff;
    *(volatile unsigned short *)0xbf900598 = 0x0fff;

    *(volatile unsigned short *)0xbf900760 = 0x0000;
    *(volatile unsigned short *)0xbf900762 = 0x0000;
    *(volatile unsigned short *)0xbf900788 = 0x0000;
    *(volatile unsigned short *)0xbf90078a = 0x0000;
    *(volatile unsigned short *)0xbf900764 = 0x0000;
    *(volatile unsigned short *)0xbf900766 = 0x0000;
    *(volatile unsigned short *)0xbf90078c = 0x0000;
    *(volatile unsigned short *)0xbf90078e = 0x0000;
    *(volatile unsigned short *)0xbf900768 = 0x0000;
    *(volatile unsigned short *)0xbf90076a = 0x0000;
    *(volatile unsigned short *)0xbf900790 = 0x7fff;
    *(volatile unsigned short *)0xbf900792 = 0x7fff;
    *(volatile unsigned short *)0xbf90076c = 0x0000;
    *(volatile unsigned short *)0xbf90076e = 0x0000;
    *(volatile unsigned short *)0xbf900794 = 0x0000;
    *(volatile unsigned short *)0xbf900796 = 0x0000;

    *(volatile unsigned short *)0xbf90033c = 0x000e;
    *(volatile unsigned short *)0xbf90073c = 0x000f;
}

void _spu2_config_initialize_hot(void)
{
    *(volatile unsigned short *)0xbf9007c0 = 0xc032;
    *(volatile unsigned short *)0xbf90019a = 0xc080;
    *(volatile unsigned short *)0xbf90059a = 0xc081;

    *(volatile unsigned short *)0xbf900188 = 0xffff;
    *(volatile unsigned short *)0xbf90018a = 0x00ff;
    *(volatile unsigned short *)0xbf900190 = 0xffff;
    *(volatile unsigned short *)0xbf900192 = 0x00ff;
    *(volatile unsigned short *)0xbf90018c = 0xffff;
    *(volatile unsigned short *)0xbf90018e = 0x00ff;
    *(volatile unsigned short *)0xbf900194 = 0xffff;
    *(volatile unsigned short *)0xbf900196 = 0x00ff;

    *(volatile unsigned short *)0xbf900588 = 0xffff;
    *(volatile unsigned short *)0xbf90058a = 0x00ff;
    *(volatile unsigned short *)0xbf900590 = 0xffff;
    *(volatile unsigned short *)0xbf900592 = 0x00ff;
    *(volatile unsigned short *)0xbf90058c = 0xffff;
    *(volatile unsigned short *)0xbf90058e = 0x00ff;
    *(volatile unsigned short *)0xbf900594 = 0xffff;
    *(volatile unsigned short *)0xbf900596 = 0x00ff;

    *(volatile unsigned short *)0xbf900198 = 0x0fff;
    *(volatile unsigned short *)0xbf900598 = 0x0fff;

    *(volatile unsigned short *)0xbf900768 = 0x0000;
    *(volatile unsigned short *)0xbf90076a = 0x0000;
    *(volatile unsigned short *)0xbf900790 = 0x7fff;
    *(volatile unsigned short *)0xbf900792 = 0x7fff;
    *(volatile unsigned short *)0xbf90076c = 0x0000;
    *(volatile unsigned short *)0xbf90076e = 0x0000;
    *(volatile unsigned short *)0xbf900794 = 0x0000;
    *(volatile unsigned short *)0xbf900796 = 0x0000;
}

void _spu2_config_before_compatible(void)
{
    *(volatile unsigned short *)0xbf9007c0 = 0xc032;

    *(volatile unsigned short *)0xbf900188 = 0xffff;
    *(volatile unsigned short *)0xbf90018a = 0x00ff;
    *(volatile unsigned short *)0xbf900190 = 0xffff;
    *(volatile unsigned short *)0xbf900192 = 0x00ff;
    *(volatile unsigned short *)0xbf90018c = 0xffff;
    *(volatile unsigned short *)0xbf90018e = 0x00ff;
    *(volatile unsigned short *)0xbf900194 = 0xffff;
    *(volatile unsigned short *)0xbf900196 = 0x00ff;

    *(volatile unsigned short *)0xbf900198 = 0x0fff;
    *(volatile unsigned short *)0xbf90033c = 0x0003;
    _spu2_config_SPDIF(1);
}
