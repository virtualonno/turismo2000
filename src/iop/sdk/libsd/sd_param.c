#include "sd_internal.h"

static volatile u_short *const s_reg_table[41] = {
    (volatile u_short *)0xbf900000,
    (volatile u_short *)0xbf900002,
    (volatile u_short *)0xbf900004,
    (volatile u_short *)0xbf900006,
    (volatile u_short *)0xbf900008,
    (volatile u_short *)0xbf90000a,
    (volatile u_short *)0xbf90000c,
    (volatile u_short *)0xbf90000e,
    (volatile u_short *)0xbf900198,
    (volatile u_short *)0xbf900760,
    (volatile u_short *)0xbf900762,
    (volatile u_short *)0xbf900764,
    (volatile u_short *)0xbf900766,
    (volatile u_short *)0xbf900768,
    (volatile u_short *)0xbf90076a,
    (volatile u_short *)0xbf90076c,
    (volatile u_short *)0xbf90076e,
    (volatile u_short *)0xbf900770,
    (volatile u_short *)0xbf900772,
    (volatile u_short *)0xbf900180,
    (volatile u_short *)0xbf900184,
    (volatile u_short *)0xbf9001a0,
    (volatile u_short *)0xbf9001a4,
    (volatile u_short *)0xbf900340,
    (volatile u_short *)0xbf900188,
    (volatile u_short *)0xbf90018c,
    (volatile u_short *)0xbf900190,
    (volatile u_short *)0xbf900194,
    (volatile u_short *)0xbf9002e0,
    (volatile u_short *)0xbf90033c,
    (volatile u_short *)0xbf9001a8,
    (volatile u_short *)0xbf90019c,
    (volatile u_short *)0xbf9001c0,
    (volatile u_short *)0xbf9001c4,
    (volatile u_short *)0xbf9001c8,
    (volatile u_short *)0xbf90019a,
    (volatile u_short *)0xbf9001a8,
    (volatile u_short *)0xbf9001ac,
    (volatile u_short *)0xbf9001ae,
    (volatile u_short *)0xbf9001b0,
    (volatile u_short *)0xbf900344
};

void sceSdSetParam(u_short entry, u_short value)
{
    u_int core = entry & 1;
    int is_core = 0;
    u_int base;
    volatile u_short *p;

    if (entry & 0x80)
        is_core = 1;
    base = (u_int)s_reg_table[(entry >> 8) & 0xff] + core * (0x400 - is_core * 0x3d8);
    p = (volatile u_short *)(((entry & 0x3e) << 3) + base);
    *p = value;
}

u_short sceSdGetParam(u_short entry)
{
    u_int core = entry & 1;
    int is_core = 0;
    u_int base;
    volatile u_short *p;

    if (entry & 0x80)
        is_core = 1;
    base = (u_int)s_reg_table[(entry >> 8) & 0xff] + core * (0x400 - is_core * 0x3d8);
    p = (volatile u_short *)(((entry & 0x3e) << 3) + base);
    return *p;
}

void sceSdSetSwitch(u_short entry, u_int value)
{
    u_int reg = (entry >> 8) & 0xff;

    *(s_reg_table[reg] + ((entry & 1) << 9)) = value;
    *(s_reg_table[reg] + ((entry & 1) << 9) + 1) = (value >> 16) & 0xff;
}

u_int sceSdGetSwitch(u_short entry)
{
    volatile u_short *base = s_reg_table[(entry >> 8) & 0xff];
    volatile u_short *p = (volatile u_short *)(((entry & 1) << 10) + (u_int)base);

    return (u_int)p[0] | ((u_int)p[1] << 16);
}

void sceSdSetAddr(u_short entry, u_int value)
{
    u_int reg = (entry >> 8) & 0xff;

    *(s_reg_table[reg] + ((entry & 1) << 9) + ((entry & 0x3e) * 3)) = value >> 17;
    if ((entry & 0xff00) != SD_A_EEA)
        *(s_reg_table[reg] + ((entry & 1) << 9) + ((entry & 0x3e) * 3) + 1) =
            (value >> 1) & 0xfff8;
}

u_int sceSdGetAddr(u_short entry)
{
    u_int reg = (entry >> 8) & 0xff;
    u_int addr = (u_int)(*(s_reg_table[reg] + ((entry & 1) << 9) + ((entry & 0x3e) * 3))) << 17;

    if ((entry & 0xff00) != SD_A_EEA)
        addr += (u_int)(*(s_reg_table[reg] + ((entry & 1) << 9) + ((entry & 0x3e) * 3) + 1)) << 1;

    return addr;
}
