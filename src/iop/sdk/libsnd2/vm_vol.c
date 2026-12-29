#define _SsVmSetVol _SsVmSetVol_decl_mismatch
#define _SsVmVSetUp _SsVmVSetUp_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsVmSetVol
#undef _SsVmVSetUp

extern long _SsVmVSetUp(short vab_id, short prog);

int _SsVmSetVol(short seq_sep_no, short vab_id, short prog,
                unsigned short voll, unsigned short volr)
{
    SeqStruct *score;
    short vc;
    int count;
    int tn_idx;
    long v;
    long mvol;
    unsigned long vl;
    unsigned long vr;
    unsigned char pan;

    count = 0;
    score = &_ss_score[seq_sep_no & 0xff][(seq_sep_no & 0xff00) >> 8];
    _SsVmVSetUp(vab_id, prog);
    _svm_cur.field_14 = seq_sep_no;
    if (volr == 0) {
        volr = 1;
    }
    if (voll == 0) {
        voll = 1;
    }

    for (vc = 0; vc < _SsVmMaxVoice; vc++) {
        if ((_snd_vmask & (1 << vc)) == 0 &&
            _svm_voice[vc].seq_sep_no == seq_sep_no &&
            _svm_voice[vc].prog == prog &&
            _svm_voice[vc].auto_vol_start == vab_id) {
            if (score->vol[score->fn_idx] != voll) {
                if (score->vol[score->fn_idx] == 0) {
                    score->vol[score->fn_idx] = 1;
                }
                {
                    int dtn;
                    long dv;
                    long dm;
                    unsigned char dp;

                    dv = (voll * voll) / 127;
                    dm = _svm_vh->mvol * 16383;
                    dv = ((dv * dm) / 16129) * _svm_pg[prog].mvol;
                    vl = dv;
                    vr = dv;
                    dp = volr;
                    if (dp < 64) {
                        vr = vr * dp;
                    } else {
                        vl = vl * dp;
                    }
                    dtn = (_svm_voice[vc].fake_program << 4) + _svm_voice[vc].priority;
                    dp = _svm_tn[dtn].pan;
                    if (dp < 64) {
                        vr = vr * dp;
                    } else {
                        vl = vl * dp;
                    }
                    dp = _svm_pg[_svm_voice[vc].prog].mpan;
                    if (dp < 64) {
                        vr = vr * dp;
                    } else {
                        vl = vl * dp;
                    }
                }
            }
            v = (_svm_voice[vc].tone * voll) / 127;
            mvol = _svm_vh->mvol * 16383;
            tn_idx = (_svm_voice[vc].fake_program << 4) + _svm_voice[vc].priority;
            vr = (unsigned long)(((v * mvol) / 16129) * _svm_pg[prog].mvol * _svm_tn[tn_idx].vol) / 16129;
            vl = (vr * (unsigned short)score->voll_save) / 127;
            vr = (vr * (unsigned short)score->volr_save) / 127;
            pan = _svm_tn[tn_idx].pan;
            if (pan < 64) {
                vr = (vr * pan) / 63;
            } else {
                vl = (vl * (127 - pan)) / 63;
            }
            pan = _svm_pg[_svm_voice[vc].prog].mpan;
            if (pan < 64) {
                vr = (vr * pan) / 63;
            } else {
                vl = (vl * (127 - pan)) / 63;
            }
            pan = volr;
            if (pan < 64) {
                vr = (vr * pan) / 63;
            } else {
                vl = (vl * (127 - pan)) / 63;
            }
            if (_svm_stereo_mono == 1) {
                if (vl < vr) {
                    vl = vr;
                } else {
                    vr = vl;
                }
            }
            vl = (vl * vl) / 16383;
            vr = (vr * vr) / 16383;
            _svm_sreg_dirty[vc] |= 0x03;
            _svm_sreg_buf.raw[vc * 8] = vl;
            _svm_sreg_buf.raw[vc * 8 + 1] = vr;
            count++;
        }
    }
    return count;
}
