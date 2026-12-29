#include "libsnd2_internal.h"

void _SsContDamper(short seq_no, short sep_no, unsigned char value)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    if (value < 64) {
        _SsVmDamperOff();
    } else {
        _SsVmDamperOn();
    }
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
