#include "libsnd2_internal.h"

void _SsSndReplay(short seq_no, short sep_no)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    score->running_status = 1;
    _ss_score[seq_no][sep_no].flags &= ~0x8;
}
