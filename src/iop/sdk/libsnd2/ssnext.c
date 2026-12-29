#include "libsnd2_internal.h"

void SsSetNext(short access_num1, short seq_num1, short access_num2, short seq_num2)
{
    SeqStruct *score1;
    SeqStruct *score2;

    score1 = &_ss_score[access_num1][seq_num1];
    score2 = &_ss_score[access_num2][seq_num2];
    score1->loop_count_byte = seq_num2;
    score1->play_mode_byte = access_num2;
    _ss_score[access_num2][seq_num2].flags |= 0x100;
    score2->running_status = 0;
}

void SsSeqSetNext(short seq_access_num1, short seq_access_num2)
{
    SeqStruct *score1;
    SeqStruct *score2;

    score1 = &_ss_score[seq_access_num1][0];
    score2 = &_ss_score[seq_access_num2][0];
    score1->play_mode_byte = seq_access_num2;
    score1->loop_count_byte = 0;
    _ss_score[seq_access_num2][0].flags |= 0x100;
    score2->running_status = 0;
}
