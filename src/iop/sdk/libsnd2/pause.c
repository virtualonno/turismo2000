#include "libsnd2_internal.h"

void _SsSndPause(short seq_no, short sep_no)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    _SsVmSeqKeyOff(seq_no | (sep_no << 8));
    score->running_status = 0;
    _ss_score[seq_no][sep_no].flags &= ~0x2;
}
