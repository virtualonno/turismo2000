#define _SsVmSetSeqVol _SsVmSetSeqVol_hdr
#define _SsVmGetSeqVol _SsVmGetSeqVol_hdr
#define _SsVmKeyOffNow _SsVmKeyOffNow_hdr
#define _SsVmVSetUp _SsVmVSetUp_hdr
#include "libsnd2_internal.h"
#undef _SsVmSetSeqVol
#undef _SsVmGetSeqVol
#undef _SsVmKeyOffNow
#undef _SsVmVSetUp

extern long _SsVmVSetUp(short vab_id, short prog);
extern void _SsVmKeyOffNow(short mode);

short _SsVmSetSeqVol(short seq_sep_no, unsigned short voll, unsigned short volr, short l_r)
{
    SeqStruct *score;
    short i;

    score = &_ss_score[seq_sep_no & 0xff][(seq_sep_no & 0xff00) >> 8];
    score->voll_save = voll;
    score->volr_save = volr;

    if ((unsigned short)score->voll_save >= 127) {
        score->voll_save = 127;
    }
    if ((unsigned short)score->volr_save >= 127) {
        score->volr_save = 127;
    }

    for (i = 0; i < _SsVmMaxVoice; i++) {
        if ((_snd_vmask & (1 << i)) == 0 &&
            _svm_voice[i].seq_sep_no == seq_sep_no &&
            _svm_voice[i].auto_vol_start == (char)score->vab_id) {
            long vol1;
            long vol2;
            long vol4;
            long vol5;
            unsigned long lv;
            unsigned long rv;
            unsigned short sl;
            unsigned short sr;
            unsigned short vl_out;
            unsigned short vr_out;
            unsigned short svl;
            unsigned short svr;
            unsigned char pan;
            short ch;
            short vvol;
            short vh_mvol;
            short pg_mvol;
            short tvol;
            short prog;
            short fprog;
            short tone;

            _SsVmVSetUp(_svm_voice[i].auto_vol_start, _svm_voice[i].fake_program);
            ch = _svm_voice[i].vol;
            vvol = _svm_voice[i].tone;
            vol1 = (vvol * score->vol[ch]) / 127;
            vol2 = vol1 * 16383;
            vh_mvol = _svm_vh->mvol;
            lv = (vh_mvol * vol2) / 16129;
            prog = _svm_voice[i].prog;
            pg_mvol = _svm_pg[prog].mvol;
            vol4 = (long)lv * pg_mvol;
            fprog = _svm_voice[i].fake_program;
            tone = _svm_voice[i].priority;
            tvol = _svm_tn[(fprog << 4) + tone].vol;
            vol5 = vol4 * tvol;
            rv = (unsigned long)vol5 / 16129;

            svl = score->voll_save;
            svr = score->volr_save;
            lv = (rv * svl) / 127;
            rv = (rv * svr) / 127;

            pan = _svm_tn[(fprog << 4) + tone].pan;
            if (pan < 64) {
                rv = (rv * pan) / 63;
            } else {
                lv = (lv * (127 - pan)) / 63;
            }

            sl = lv;
            sr = rv;

            pan = _svm_pg[_svm_voice[i].prog].mpan;
            if (pan < 64) {
                sr = (sr * pan) / 63;
            } else {
                sl = (sl * (127 - pan)) / 63;
            }

            pan = _svm_voice[i].pan;
            if (pan < 64) {
                sr = (sr * pan) / 63;
            } else {
                sl = (sl * (127 - pan)) / 63;
            }

            if (_svm_stereo_mono == 1) {
                if (sr > sl) {
                    sl = sr;
                } else {
                    sr = sl;
                }
            }

            vl_out = (sl * sl) / 16383;
            vr_out = (sr * sr) / 16383;
            _svm_sreg_dirty[i] |= 3;
            _svm_sreg_buf.raw[i * 8] = vl_out;
            _svm_sreg_buf.raw[i * 8 + 1] = vr_out;
        }
    }

    return seq_sep_no;
}

short _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr)
{
    SeqStruct *score;

    score = &_ss_score[seq_sep_no & 0xff][(seq_sep_no & 0xff00) >> 8];
    _svm_cur.field_14 = seq_sep_no;
    *voll = score->voll_save;
    *volr = score->volr_save;
    return (short)_svm_cur.field_14;
}

short _SsVmGetSeqLVol(short seq_sep_no)
{
    SeqStruct *score;

    score = &_ss_score[seq_sep_no & 0xff][(seq_sep_no & 0xff00) >> 8];
    _svm_cur.field_14 = seq_sep_no;
    return score->voll_save;
}

short _SsVmGetSeqRVol(short seq_sep_no)
{
    SeqStruct *score;

    score = &_ss_score[seq_sep_no & 0xff][(seq_sep_no & 0xff00) >> 8];
    _svm_cur.field_14 = seq_sep_no;
    return score->volr_save;
}

void _SsVmSeqKeyOff(short seq_sep_no)
{
    unsigned char i;

    for (i = 0; i < _SsVmMaxVoice; i++) {
        if ((_snd_vmask & (1 << i)) == 0 && _svm_voice[i].seq_sep_no == seq_sep_no) {
            _svm_cur.field_18 = i;
            _SsVmKeyOffNow(0);
        }
    }
}
