#include "libsnd2_internal.h"

void _SsSndNextSep(short seq_no, short sep_no)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    score->nrpn_init = 1;
    score->loop_flag = 0;
    _ss_score[seq_no][sep_no].flags &= ~0x100;
    _ss_score[seq_no][sep_no].flags &= ~0x8;
    _ss_score[seq_no][sep_no].flags &= ~0x2;
    _ss_score[seq_no][sep_no].flags &= ~0x4;
    _ss_score[seq_no][sep_no].flags &= ~0x200;
    score->running_status = 1;
    score->read_pos = score->loop_pos;
    _ss_score[seq_no][sep_no].flags |= 0x1;
}
