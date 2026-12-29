#include "libsnd2_internal.h"

void _SsSndSetReplayMode(short sep_no, short seq_no)
{
    SeqStruct *score;

    score = &_ss_score[sep_no][seq_no];
    if ((score->flags & 0x04) || (score->flags & 0x200)) {
        return;
    }
    if (score->flags & 0x100) {
        return;
    }
    _ss_score[sep_no][seq_no].flags &= ~0x02;
    _ss_score[sep_no][seq_no].flags |= 0x08;
    _ss_score[sep_no][seq_no].flags |= 0x01;
}

void SsSeqReplay(short seq_access_num)
{
    _SsSndSetReplayMode(seq_access_num, 0);
}

void SsSepReplay(short sep_access_num, short seq_num)
{
    _SsSndSetReplayMode(sep_access_num, seq_num);
}
