#define _SsVmSeKeyOn _SsVmSeKeyOn_hdr
#include "libsnd2_internal.h"
#undef _SsVmSeKeyOn

extern long _SsVmSeKeyOn(short vab_id, short prog, unsigned short note, short pitch,
                         unsigned short voll, unsigned short volr);

long SsVoKeyOn(long vab_pro, long pitch, unsigned short volL, unsigned short volR)
{
    unsigned short note = (unsigned long)pitch >> 8;

    return _SsVmSeKeyOn((short)(vab_pro >> 8), (short)(vab_pro & 0xff),
                        note, (short)(pitch & 0xff),
                        volL, volR);
}
