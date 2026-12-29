#define _SsVmKeyOffNow _SsVmKeyOffNow_hdr
#include "libsnd2_internal.h"
#undef _SsVmKeyOffNow

void _SsVmKeyOffNow(short mode)
{
    unsigned short vc;
    unsigned short key2;
    unsigned short key1;

    vc = _svm_cur.field_18;
    if (vc < 16) {
        key1 = 1 << vc;
        key2 = 0;
    } else {
        key1 = 0;
        key2 = 1 << (vc - 16);
    }

    _svm_voice[vc].b_auto_vol = 0;
    _svm_voice[vc].pitch = 0;
    _svm_voice[vc].vagIdx = 0;

    _svm_okof1 |= key1;
    _svm_okof2 |= key2;
    _svm_okon1 &= ~_svm_okof1;
    _svm_okon2 &= ~_svm_okof2;
}
