#define _SsVmVSetUp _SsVmVSetUp_hdr
#define _svm_cur _svm_cur_hdr
#include "libsnd2_internal.h"
#undef _SsVmVSetUp
#undef _svm_cur

typedef struct SvmCurState {
    char tones;
    char vabId;
    char note;
    char fine;
    char voll;
    char pan;
    char prog;
    char fake_prog;
    char field_08;
    char field_09;
    char mvol;
    char mpan;
    char tone;
    char vol;
    char tpan;
    char prior;
    unsigned char center;
    char shift;
    unsigned char mode;
    char pad_13;
    short seq_sep_no;
    short vagIdx;
    short voice;
} SvmCurState;

extern SvmCurState _svm_cur;

long _SsVmVSetUp(short vab_id, short prog)
{
    if (vab_id < 0 || vab_id >= 16) {
        return -1;
    }
    if (_svm_vab_used[vab_id] != 1 || prog >= kMaxPrograms) {
        return -1;
    }

    _svm_vh = _svm_vab_vh[vab_id];
    _svm_pg = _svm_vab_pg[vab_id];
    _svm_tn = _svm_vab_tn[vab_id];
    _svm_cur.vabId = vab_id;
    _svm_cur.prog = prog;
    _svm_cur.fake_prog = _svm_pg[prog].reserved1;
    return 0;
}
