#include "libsnd2_internal.h"

void _SsContResetAll(short seq_no, short sep_no)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    SsUtReverbOff();
    _SsVmDamperOff();
    score->programs[score->fn_idx] = score->fn_idx;
    score->rpn_msb = 0;
    score->rpn_lsb = 0;
    score->vol[score->fn_idx] = 127;
    score->panpot[score->fn_idx] = 64;
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
