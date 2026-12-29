#include "libsnd2_internal.h"

void _SsSetProgramChange(short seq_no, short sep_no, unsigned char prog)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    score->programs[score->fn_idx] = prog;
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
