#include "libsnd2_internal.h"

void _SsSndSetDecres(short sep_no, short seq_no, short vol, long v_time)
{
    _SsSndSetVolData(sep_no, seq_no, -vol, v_time);
    _ss_score[sep_no][seq_no].flags |= 0x20;
    _ss_score[sep_no][seq_no].flags &= ~0x10;
}

void SsSeqSetDecrescendo(short seq_access_num, short vol, long v_time)
{
    _SsSndSetDecres(seq_access_num, 0, vol, v_time);
}

void SsSepSetDecrescendo(short sep_access_num, short seq_num, short vol, long v_time)
{
    _SsSndSetDecres(sep_access_num, seq_num, vol, v_time);
}
