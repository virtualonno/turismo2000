#define _SsVmPitchBend _SsVmPitchBend_decl_mismatch
#define _svm_cur _svm_cur_decl_mismatch
#define _svm_voice _svm_voice_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsVmPitchBend
#undef _svm_cur
#undef _svm_voice

typedef struct {
    short vagIdx;
    short vabId;
    unsigned short pitch;
    short note;
    short tone;
    char pan;
    char pad0b;
    short vol;
    unsigned short pad0e;
    short seq_sep_no;
    short fake_program;
    short prog;
    unsigned short priority;
    short auto_vol_start;
    short auto_vol_end;
    unsigned char auto_vol_active;
    unsigned char b_auto_vol;
    short auto_vol_dt1;
    short auto_vol_dt2;
    short auto_vol_cnt;
    short auto_vol_step;
    short auto_pan_start;
    short auto_pan_end;
    short auto_pan_dt1;
    short auto_pan_dt2;
    short auto_pan_cnt;
    short auto_pan_step;
    short voll;
    short volr;
    short key_stat;
} SndVoiceLocal;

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

extern SndVoiceLocal _svm_voice[VOICE_MAX];
extern SvmCurLocal _svm_cur;
extern unsigned short note2pitch2(unsigned short note, unsigned short fine);

short _SsVmPBVoice(short vc, short seq_sep_no, short vab_id, short prog, unsigned short pitch)
{
    short delta;
    unsigned short tone_idx;
    unsigned short base_note;
    unsigned short note;
    unsigned short fine;

    delta = pitch - 64;
    if (_svm_voice[vc].seq_sep_no == seq_sep_no &&
        _svm_voice[vc].auto_vol_start == vab_id &&
        _svm_voice[vc].prog == prog) {
        tone_idx = _svm_cur.fake_program * 16 + _svm_voice[vc].priority;
        base_note = _svm_voice[vc].pad0e;
        if (delta > 0) {
            note = base_note + (delta * _svm_tn[tone_idx].pbmax) / 63;
            fine = ((delta * _svm_tn[tone_idx].pbmax) % 63) * 2;
        } else if (delta < 0) {
            note = base_note + (delta * _svm_tn[tone_idx].pbmin) / 64 - 1;
            fine = ((delta * _svm_tn[tone_idx].pbmin) % 64) * 2 + 127;
        } else {
            note = base_note;
            fine = 0;
        }
        _svm_cur.tone = _svm_voice[vc].priority;
        _svm_cur.voice = vc;
        _svm_sreg_buf.raw[vc * 8 + 2] = note2pitch2(note, fine);
        _svm_sreg_dirty[vc] |= 0x04;
        return 1;
    }
    return 0;
}

int _SsVmPitchBend(short seq_sep_no, short vab_id, short prog, short pitch)
{
    short vc;
    int count;

    _SsVmVSetUp(vab_id, prog);
    _svm_cur.seq_sep_no = seq_sep_no;
    count = 0;
    for (vc = 0; vc < _SsVmMaxVoice; vc++) {
        count += _SsVmPBVoice(vc, seq_sep_no, vab_id, prog, pitch);
    }
    return count;
}
