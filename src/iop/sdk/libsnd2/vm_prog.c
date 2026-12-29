#define _SsVmVSetUp _SsVmVSetUp_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsVmVSetUp

extern int _SsVmVSetUp(short vab_id, short prog);

short _SsVmSetProgVol(short vab_id, short prog, unsigned char mvol)
{
    if (_SsVmVSetUp(vab_id, prog)) {
        return -1;
    }
    _svm_pg[prog].mvol = mvol;
    return _svm_pg[prog].mvol;
}

short _SsVmGetProgVol(short vab_id, short prog)
{
    if (_SsVmVSetUp(vab_id, prog)) {
        return -1;
    }
    return _svm_pg[prog].mvol;
}

short _SsVmSetProgPan(short vab_id, short prog, unsigned char mpan)
{
    if (_SsVmVSetUp(vab_id, prog)) {
        return -1;
    }
    _svm_pg[prog].mpan = mpan;
    return _svm_pg[prog].mpan;
}

short _SsVmGetProgPan(short vab_id, short prog)
{
    if (_SsVmVSetUp(vab_id, prog)) {
        return -1;
    }
    return _svm_pg[prog].mpan;
}
