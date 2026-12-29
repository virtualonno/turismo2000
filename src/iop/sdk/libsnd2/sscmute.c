#include "libsnd2_internal.h"

void SsChannelMute(short sep_access_num, short seq_num, long channels)
{
    SeqStruct *score;

    score = &_ss_score[sep_access_num][seq_num];
    score->crescendo_time = channels;
}

long SsGetChannelMute(short sep_access_num, short seq_num)
{
    SeqStruct *score;

    score = &_ss_score[sep_access_num][seq_num];
    return score->crescendo_time;
}
