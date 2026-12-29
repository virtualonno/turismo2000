#define _SsVmAlloc _SsVmAlloc_decl_mismatch
#define _svm_cur _svm_cur_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsVmAlloc
#undef _svm_cur

typedef struct {
    unsigned char field_00;
    char vab_id;
    unsigned char field_02;
    unsigned char field_03;
    unsigned char field_04;
    unsigned char field_05;
    unsigned char field_06;
    char fake_program;
    unsigned char field_08;
    unsigned char field_09;
    unsigned short field_0a;
    char tone;
    unsigned char field_0d;
    unsigned char field_0e;
    char prior;
    unsigned short field_10;
    unsigned short field_12;
    short seq_sep_no;
    short vag_idx;
    short voice;
} SvmCurLocal;

extern SvmCurLocal _svm_cur;

unsigned char _SsVmAlloc(void)
{
    unsigned char i;
    unsigned char ret;
    unsigned char best;
    unsigned char found;
    unsigned short min_pri;
    unsigned short min_env;
    unsigned short max_age;

    ret = 99;
    min_env = 0xffff;
    found = 0;
    max_age = 0;
    best = 99;
    min_pri = _svm_cur.prior;

    for (i = 0; i < _SsVmMaxVoice; i++) {
        if ((_snd_vmask & (1 << i)) != 0) {
            continue;
        }
        if ((char)_svm_voice[i].b_auto_vol == 0 && (unsigned short)_svm_voice[i].note == 0) {
            ret = i;
            break;
        }
        if (_svm_voice[i].auto_vol_end < min_pri) {
            min_pri = _svm_voice[i].auto_vol_end;
            best = i;
            min_env = _svm_voice[i].note;
            max_age = _svm_voice[i].vabId;
            found = 1;
        } else if (_svm_voice[i].auto_vol_end == min_pri) {
            found++;
            if ((unsigned short)_svm_voice[i].note < min_env) {
                max_age = _svm_voice[i].vabId;
                min_env = _svm_voice[i].note;
                best = i;
            } else if ((unsigned short)_svm_voice[i].note == min_env) {
                if (_svm_voice[i].vabId > max_age) {
                    max_age = _svm_voice[i].vabId;
                    best = i;
                }
            }
        }
    }

    if (ret == 99) {
        if (found != 0) {
            ret = best;
        } else {
            ret = _SsVmMaxVoice;
        }
    }

    if (ret < _SsVmMaxVoice) {
        for (i = 0; i < _SsVmMaxVoice; i++) {
            if ((_snd_vmask & (1 << i)) == 0) {
                _svm_voice[i].vabId++;
            }
        }
                _svm_voice[ret].vabId = 0;
        _svm_voice[ret].auto_vol_end = _svm_cur.prior;
        _svm_voice[ret].auto_pan_dt1 = 0;
        _svm_voice[ret].auto_vol_dt1 = 0;
    }

    return ret;
}
