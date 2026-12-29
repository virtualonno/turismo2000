#include "libsnd2_internal.h"

void _SsContRpn2(short seq_no, short sep_no, unsigned char value)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    score->rpn_lsb = value;
    score->nrpn_active++;
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
