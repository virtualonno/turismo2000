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
    char center;
    char shift;
    unsigned char mode;
    char pad_13;
    short seq_sep_no;
    short vagIdx;
    short voice;
} SvmCurState;

extern SvmCurState _svm_cur;

void vmNoiseOn(unsigned char vc)
{
    long note_vol;
    long master_vol;
    unsigned long lv;
    unsigned long rv;
    unsigned long voll;
    unsigned long volr;
    unsigned long pan;
    unsigned short reg_idx;
    unsigned int v;
    SeqStruct *score;
    unsigned short key2;
    unsigned short key1;
    short i;
    short seq_sep_no;

    seq_sep_no = _svm_cur.seq_sep_no;
    note_vol = _svm_cur.voll;
    master_vol = _svm_vh->mvol * 16383;
    lv = (note_vol * master_vol) / 16129;
    rv = (unsigned long)(lv * _svm_cur.mvol * _svm_cur.vol) / 16129;
    score = &_ss_score[seq_sep_no & 0xff][(seq_sep_no & 0xff00) >> 8];

    lv = rv;
    if (seq_sep_no != 33) {
        lv = (rv * (unsigned short)score->voll_save) / 127;
        rv = (rv * (unsigned short)score->volr_save) / 127;
    }

    pan = _svm_cur.tpan;
    if (pan < 64) {
        volr = (rv * pan) / 63;
        voll = lv;
    } else {
        voll = (lv * (127 - pan)) / 63;
        volr = rv;
    }

    pan = _svm_cur.mpan;
    if (pan < 64) {
        volr = (volr * pan) / 63;
    } else {
        voll = (voll * (127 - pan)) / 63;
    }

    pan = _svm_cur.pan;
    if (pan < 64) {
        volr = (pan * volr) / 63;
    } else {
        voll = (voll * (127 - pan)) / 63;
    }

    if (_svm_stereo_mono == 1) {
        if (voll < volr) {
            voll = volr;
        } else {
            volr = voll;
        }
    }

    if (_svm_cur.seq_sep_no != 33) {
        voll = (voll * voll) / 16383;
        volr = (volr * volr) / 16383;
    }

    v = vc;
    SpuSetNoiseClock((_svm_cur.note - _svm_cur.center) & 0x3f);

    reg_idx = v * 8;
    _svm_sreg_buf.raw[reg_idx] = voll;
    _svm_sreg_buf.raw[reg_idx + 1] = volr;
    _svm_sreg_dirty[v] |= 3;

    if (v < 16) {
        key1 = 1 << v;
        key2 = 0;
    } else {
        key1 = 0;
        key2 = 1 << (v - 16);
    }

    _svm_voice[vc].pitch = 10;

    for (i = 0; i < _SsVmMaxVoice; i++) {
        if ((_snd_vmask & (1 << i)) == 0) {
            _svm_voice[i].b_auto_vol &= 1;
        }
    }

    _svm_voice[vc].b_auto_vol = 2;

    _svm_okon1 |= key1;
    _svm_okon2 |= key2;
    _svm_okof1 &= ~_svm_okon1;
    _svm_okof2 &= ~_svm_okon2;

    if (_svm_cur.mode & 4) {
        _svm_orev1 |= key1;
        _svm_orev2 |= key2;
    } else {
        _svm_orev1 &= ~key1;
        _svm_orev2 &= ~key2;
    }

    _svm_onos1 = key1;
    _svm_onos2 = key2;
}
