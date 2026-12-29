#define _SsVmSetSeqVol _SsVmSetSeqVol_header_decl
#include "libsnd2_internal.h"
#undef _SsVmSetSeqVol

extern void _SsVmSetSeqVol(short seq_sep_no, unsigned short voll, unsigned short volr, short l_r);

void _SsSndSetVol(short sep_no, short seq_no, short voll, short volr)
{
    SeqStruct *score;

    score = &_ss_score[sep_no][seq_no];
    if (score->flags != 1) {
        score->voll_save = voll;
        score->volr_save = volr;
    } else {
        _SsVmSetSeqVol(sep_no | (seq_no << 8), voll, volr, 1);
    }
}

void SsSeqSetVol(short seq_access_num, short voll, short volr)
{
    _SsSndSetVol(seq_access_num, 0, voll, volr);
}

void SsSepSetVol(short sep_access_num, short seq_num, short voll, short volr)
{
    _SsSndSetVol(sep_access_num, seq_num, voll, volr);
}

void SsSeqGetVol(short access_num, short seq_num, short *voll, short *volr)
{
    _SsVmGetSeqVol(access_num | (seq_num << 8), voll, volr);
}
