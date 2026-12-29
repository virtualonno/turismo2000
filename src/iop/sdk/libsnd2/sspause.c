#include "libsnd2_internal.h"

void _SsSndSetPauseMode(short sep_no, short seq_no)
{
    SeqStruct *score;

    score = &_ss_score[sep_no][seq_no];
    _SsVmGetSeqVol(sep_no | (seq_no << 8), &score->vol_target, &score->vol_cur);
    _ss_score[sep_no][seq_no].flags &= ~0x01;
    _ss_score[sep_no][seq_no].flags &= ~0x08;
    _ss_score[sep_no][seq_no].flags |= 0x02;
}

void SsSeqPause(short seq_access_num)
{
    _SsSndSetPauseMode(seq_access_num, 0);
}

void SsSepPause(short sep_access_num, short seq_num)
{
    _SsSndSetPauseMode(sep_access_num, seq_num);
}
