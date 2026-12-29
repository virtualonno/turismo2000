#define _SsVmSetSeqVol _SsVmSetSeqVol_header_decl
#include "libsnd2_internal.h"
#undef _SsVmSetSeqVol

extern void _SsVmSetSeqVol(short seq_sep_no, unsigned short voll, unsigned short volr, short l_r);

void Snd_SetPlayMode(short sep_no, short seq_no, char mode, short l_count)
{
    SeqStruct *score;

    score = &_ss_score[sep_no][seq_no];
    score->read_pos = score->loop_pos;
    score->next_sep_pos = score->loop_pos;
    score->loop_start_pos = score->loop_pos;
    _ss_score[sep_no][seq_no].flags &= ~0x200;
    _ss_score[sep_no][seq_no].flags &= ~0x04;
    score->nrpn_init = l_count;

    if (mode == SSPLAY_PLAY) {
        _ss_score[sep_no][seq_no].flags |= 0x01;
        score->running_status = 1;
        score->loop_flag = 0;
        _SsVmSetSeqVol(sep_no | (seq_no << 8), score->voll_save, score->volr_save, 1);
    } else if (mode == SSPLAY_PAUSE) {
        _ss_score[sep_no][seq_no].flags |= 0x02;
    }
}
