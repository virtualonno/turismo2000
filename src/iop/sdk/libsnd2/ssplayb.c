#define _SsVmSetSeqVol _SsVmSetSeqVol_header_decl
#include "libsnd2_internal.h"
#undef _SsVmSetSeqVol

extern void _SsVmSetSeqVol(short seq_sep_no, unsigned short voll, unsigned short volr, short l_r);

void SsPlayBack(short access_num, short seq_num, short l_count)
{
    SeqStruct *score;

    score = &_ss_score[access_num][seq_num];
    _ss_score[access_num][seq_num].flags &= ~0x200;
    _ss_score[access_num][seq_num].flags &= ~0x04;
    _ss_score[access_num][seq_num].flags |= 0x01;
    score->nrpn_init = l_count;
    score->loop_flag = 0;
    score->read_pos = score->loop_pos;
    _SsVmSetSeqVol(access_num | (seq_num << 8), score->voll_save, score->volr_save, 0);
}
