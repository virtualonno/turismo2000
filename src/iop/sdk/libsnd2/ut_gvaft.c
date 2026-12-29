#define _SsVmVSetUp _SsVmVSetUp_hdr
#include "libsnd2_internal.h"
#undef _SsVmVSetUp

extern int _SsVmVSetUp(short vab_id, short prog);

unsigned long SsUtGetVagAddrFromTone(short vabId, short progId, short toneId)
{
    short vagId;

    if (_SsVmVSetUp(vabId, progId) != -1) {
        vagId = _svm_tn[(*(signed char *)&_svm_cur.field_07) * 16 + toneId].vag;
        if ((vagId & 1) > 0) {
            return (((unsigned short *)&_svm_pg[(vagId - 1) / 2].reserved2)[0] << 4)
                   | ((short)gVabOffet[*(signed char *)&_svm_cur.field_01] << 20);
        } else {
            return (((unsigned short *)&_svm_pg[(vagId - 1) / 2].reserved2)[1] << 4)
                   | ((short)gVabOffet[*(signed char *)&_svm_cur.field_01] << 20);
        }
    }
    return -1;
}
