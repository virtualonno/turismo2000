#include "libsnd2_internal.h"

void _SsSndSetCres(short sep_no, short seq_no, short vol, long v_time)
{
    _SsSndSetVolData(sep_no, seq_no, vol, v_time);
    _ss_score[sep_no][seq_no].flags |= 0x10;
    _ss_score[sep_no][seq_no].flags &= ~0x20;
}

void SsSeqSetCrescendo(short seq_access_num, short vol, long v_time)
{
    _SsSndSetCres(seq_access_num, 0, vol, v_time);
}

void SsSepSetCrescendo(short sep_access_num, short seq_num, short vol, long v_time)
{
    _SsSndSetCres(sep_access_num, seq_num, vol, v_time);
}
