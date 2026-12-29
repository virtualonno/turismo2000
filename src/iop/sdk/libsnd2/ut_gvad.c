#define _SsVmVSetUp _SsVmVSetUp_hdr
#include "libsnd2_internal.h"
#undef _SsVmVSetUp

extern int _SsVmVSetUp(short vab_id, short prog);

long SsUtGetVagAddr(short vabId, short vagId)
{
    if (_SsVmVSetUp(vabId, 0) != -1) {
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
