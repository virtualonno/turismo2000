#include "libsnd2_internal.h"

void SsSetLoop(short access_num, short seq_num, short l_count)
{
    SeqStruct *score;

    score = &_ss_score[access_num][seq_num];
    score->nrpn_init = l_count;
    score->loop_flag = 0;
}

short SsIsEos(short access_num, short seq_num)
{
    SeqStruct *score;

    score = &_ss_score[access_num][seq_num];
    return score->running_status;
}
