#include "libsnd2_internal.h"

unsigned char *SsGetCurrentPoint(short sep_access_num, short seq_num)
{
    SeqStruct *score;

    score = &_ss_score[sep_access_num][seq_num];
    return score->read_pos;
}
