#define _SsVmSeKeyOff _SsVmSeKeyOff_hdr
#include "libsnd2_internal.h"
#undef _SsVmSeKeyOff

extern long _SsVmSeKeyOff(short vab_id, short prog, unsigned short note, short pitch);

long SsVoKeyOff(long vab_pro, long pitch)
{
    unsigned short note = (unsigned long)pitch >> 8;

    return _SsVmSeKeyOff((short)(vab_pro >> 8), (short)(vab_pro & 0xff),
                         note, (short)(pitch & 0xff));
}
