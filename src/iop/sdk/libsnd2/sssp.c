#include "libsnd2_internal.h"

int SsSetCurrentPoint(short sep_access_num, short seq_num, unsigned char *point)
{
    SeqStruct *score;
    int ret = -1;

    score = &_ss_score[sep_access_num][seq_num];
    if (point != 0) {
        score->read_pos = point;
        ret = 0;
    }
    return ret;
}
