#define _svm_cur _svm_cur_hdr
#include "libsnd2_internal.h"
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

unsigned char _SsVmSelectToneAndVag(unsigned char *tones, unsigned char *vags)
{
    unsigned char count;
    char i;

    count = 0;
    for (i = 0; i < _svm_cur.tones; i++) {
        if (_svm_tn[(_svm_cur.fake_prog * 16) + i].min <= _svm_cur.note &&
            _svm_tn[(_svm_cur.fake_prog * 16) + i].max >= _svm_cur.note) {
            vags[count] = _svm_tn[(_svm_cur.fake_prog * 16) + i].vag;
            tones[count++] = i;
        }
    }

    return count;
}
