#include "libsnd2_internal.h"

void _SsContExternal(short seq_no, short sep_no, unsigned char value)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    SsUtSetReverbDepth(value, value);
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
