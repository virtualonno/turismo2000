#define _SsVmKeyOn _SsVmKeyOn_hdr
#define _SsVmKeyOff _SsVmKeyOff_hdr
#define _SsVmSeKeyOn _SsVmSeKeyOn_hdr
#define _SsVmSeKeyOff _SsVmSeKeyOff_hdr
#define _SsVmKeyOffNow _SsVmKeyOffNow_hdr
#define _SsVmKeyOnNow _SsVmKeyOnNow_hdr
#define _SsVmVSetUp _SsVmVSetUp_hdr
#define _SsVmAlloc _SsVmAlloc_hdr
#define _svm_cur _svm_cur_hdr
#include "libsnd2_internal.h"
#undef _SsVmKeyOn
#undef _SsVmKeyOff
#undef _SsVmSeKeyOn
#undef _SsVmSeKeyOff
#undef _SsVmKeyOffNow
#undef _SsVmKeyOnNow
#undef _SsVmVSetUp
#undef _SsVmAlloc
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
extern unsigned char _SsVmAlloc(unsigned char voice_count);
extern long _SsVmVSetUp(short vab_id, short prog);
extern unsigned char _SsVmSelectToneAndVag(unsigned char *tones, unsigned char *vags);
extern void vmNoiseOn(unsigned char vc);
extern void vmNoiseOff(unsigned char vc);
extern unsigned short note2pitch(void);
extern void _SsVmKeyOnNow(unsigned char voice_count, unsigned short pitch);
extern void _SsVmKeyOffNow(short mode);

long _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, unsigned short note);

long _SsVmKeyOn(short seq_sep_no, short vab_id, short prog, unsigned short note,
                unsigned short voll, unsigned short volr)
{
    unsigned char vag_nums[128];
    unsigned char tone_nums[128];
    SeqStruct *score;
    unsigned char count;
    unsigned char i;
    short vc;
    long ret;

    ret = 0;
    score = &_ss_score[seq_sep_no & 0xff][(seq_sep_no & 0xff00) >> 8];

    if (_SsVmVSetUp(vab_id, prog) != 0) {
        return -1;
    }

    _svm_cur.seq_sep_no = seq_sep_no;
    _svm_cur.note = note;
    _svm_cur.fine = 0;

    if (seq_sep_no == 33) {
        _svm_cur.voll = voll;
    } else {
        _svm_cur.voll = (voll * score->vol[score->fn_idx]) / 127;
    }

    _svm_cur.pan = volr;
    _svm_cur.mvol = _svm_pg[prog].mvol;
    _svm_cur.mpan = _svm_pg[prog].mpan;
    _svm_cur.tones = _svm_pg[prog].tones;

    if (_svm_cur.fake_prog >= _svm_vh->ps) {
        return -1;
    }

    if (voll == 0) {
        ret = _SsVmKeyOff(seq_sep_no, vab_id, prog, note);
    } else {
        count = _SsVmSelectToneAndVag(tone_nums, vag_nums);
        for (i = 0; i < count; i++) {
            unsigned short idx;
            unsigned char t;

            _svm_cur.vagIdx = vag_nums[i];
            t = tone_nums[i];
            _svm_cur.tone = t;
            idx = (_svm_cur.fake_prog * 16) + (char)t;
            _svm_cur.prior = _svm_tn[idx].prior;
            _svm_cur.vol = _svm_tn[idx].vol;
            _svm_cur.tpan = _svm_tn[idx].pan;
            _svm_cur.center = _svm_tn[idx].center;
            _svm_cur.shift = _svm_tn[idx].shift;
            _svm_cur.mode = _svm_tn[idx].mode;

            vc = _SsVmAlloc(0);
            _svm_cur.voice = vc;
            if (vc < _SsVmMaxVoice) {
                _svm_voice[vc].b_auto_vol = 1;
                _svm_voice[_svm_cur.voice].vabId = 0;
                _svm_voice[_svm_cur.voice].seq_sep_no = seq_sep_no;
                _svm_voice[_svm_cur.voice].auto_vol_start = _svm_cur.vabId;
                _svm_voice[_svm_cur.voice].fake_program = _svm_cur.fake_prog;
                _svm_voice[_svm_cur.voice].prog = prog;
                if (seq_sep_no != 33) {
                    _svm_voice[_svm_cur.voice].tone = voll;
                    _svm_voice[_svm_cur.voice].vol = score->fn_idx;
                }
                _svm_voice[_svm_cur.voice].pan = volr;
                _svm_voice[_svm_cur.voice].key_stat = _svm_cur.voll;
                _svm_voice[_svm_cur.voice].priority = _svm_cur.tone;
                _svm_voice[_svm_cur.voice].pad0e = note;
                _svm_voice[_svm_cur.voice].auto_vol_end = _svm_cur.prior;
                _svm_voice[_svm_cur.voice].vagIdx = _svm_cur.vagIdx;
                _SsVmDoAllocate();
                if (_svm_cur.vagIdx == 255) {
                    vmNoiseOn(_svm_cur.voice);
                } else {
                    _SsVmKeyOnNow(count, note2pitch());
                }
                ret |= (1 << _svm_cur.voice);
            } else {
                ret = -1;
            }
        }
    }

    return ret;
}

long _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, unsigned short note)
{
    unsigned char i;
    long count;

    count = 0;
    for (i = 0; i < _SsVmMaxVoice; i++) {
        if ((_snd_vmask & (1 << i)) == 0) {
            if (_svm_voice[i].pad0e == note &&
                _svm_voice[i].prog == prog &&
                _svm_voice[i].seq_sep_no == seq_sep_no &&
                _svm_voice[i].auto_vol_start == vab_id) {
                if (_svm_voice[i].vagIdx == 255) {
                    vmNoiseOff(i);
                    count++;
                } else {
                    _svm_cur.voice = i;
                    _SsVmKeyOffNow(0);
                    count++;
                }
            }
        }
    }

    return count;
}

long _SsVmSeKeyOn(short vab_id, short prog, unsigned short note, short pitch,
                  unsigned short voll, unsigned short volr)
{
    unsigned short vol;
    unsigned short pan;

    if (voll == volr) {
        pan = 64;
        vol = voll;
    } else if (voll > volr) {
        vol = voll;
        pan = (volr * 64) / voll;
    } else {
        vol = volr;
        pan = 127 - (voll * 64) / volr;
    }

    return _SsVmKeyOn(33, vab_id, prog, note, vol, pan);
}

long _SsVmSeKeyOff(short vab_id, short prog, unsigned short note, short pitch)
{
    return _SsVmKeyOff(33, vab_id, prog, note);
}

void KeyOnCheck(void)
{
}
