#include "libsnd2_internal.h"

void _SsSetPitchBend(short seq_no, short sep_no)
{
    SeqStruct *score;
    unsigned char data;
    short ch;

    score = &_ss_score[seq_no][sep_no];
    ch = score->fn_idx;
    data = *score->read_pos++;
    _SsVmPitchBend(seq_no | (sep_no << 8), (char)score->vab_id,
                   score->programs[ch], data);
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
