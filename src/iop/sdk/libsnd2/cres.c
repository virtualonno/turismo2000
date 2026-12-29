#define _SsVmSetSeqVol _SsVmSetSeqVol_decl_mismatch
#define _SsVmGetSeqVol _SsVmGetSeqVol_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsVmSetSeqVol
#undef _SsVmGetSeqVol

extern void _SsVmSetSeqVol(short seq_sep_no, unsigned short voll,
                           unsigned short volr, short l_count);
extern void _SsVmGetSeqVol(short seq_sep_no, unsigned short *voll,
                           unsigned short *volr);

void _SsSndCrescendo(short seq_no, short sep_no)
{
    SeqStruct *score;
    unsigned short voll;
    unsigned short volr;
    long num;
    short ns;
    long diff;
    long vl;
    long vr;

    score = &_ss_score[seq_no][sep_no];
    score->tempo_acc++;
    if (score->tempo_delta < score->tempo_acc) {
        _ss_score[seq_no][sep_no].flags &= ~0x10;
    } else {
        ns = score->next_seq;
        num = ns * score->tempo_acc;
        if (ns == 0) {
            diff = 0;
        }
        diff = num / score->tempo_delta;
        diff -= score->next_sep;
        if (diff != 0) {
            score->next_sep += diff;
            _SsVmGetSeqVol(seq_no | (sep_no << 8), &voll, &volr);
            vl = voll + diff;
            if (vl > 127) {
                vl = 127;
            }
            if (vl < 0) {
                vl = 0;
            }
            vr = volr + diff;
            if (vr > 127) {
                vr = 127;
            }
            if (vr < 0) {
                vr = 0;
            }
            _SsVmSetSeqVol(seq_no | (sep_no << 8), vl, vr, 1);
            if ((vl == 127 && vr == 127) || (vl == 0 && vr == 0)) {
                _ss_score[seq_no][sep_no].flags &= ~0x10;
            }
        }
    }
    _SsVmGetSeqVol(seq_no | (sep_no << 8), (unsigned short *)&score->vol_target,
                   (unsigned short *)&score->vol_cur);
}
