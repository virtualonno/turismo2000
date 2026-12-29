#include "libsnd2_internal.h"

void _SsSndSetVolData(short sep_no, short seq_no, short vol, long v_time)
{
    SeqStruct *score;

    score = &_ss_score[sep_no][seq_no];
    if (score->flags & 0x04) {
        return;
    }
    if (score->flags & 0x100) {
        return;
    }
    if (vol == 0) {
        return;
    }
    score->next_seq = vol;
    score->tempo_delta = v_time;
    score->tempo_acc = 0;
    score->next_sep = 0;
}
