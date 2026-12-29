#include "libsnd2_internal.h"

void _SsContBankChange(short seq_no, short sep_no)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    score->vab_id = *score->read_pos++;
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
