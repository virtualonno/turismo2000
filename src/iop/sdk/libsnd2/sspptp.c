#define _SsVmSetSeqVol _SsVmSetSeqVol_header_decl
#include "libsnd2_internal.h"
#undef _SsVmSetSeqVol

extern void _SsVmSetSeqVol(short seq_sep_no, unsigned short voll, unsigned short volr, short l_r);

void SsSeqPlayPtoP(short seq_access_num, short seq_num, unsigned char *start_point,
                   unsigned char *end_point, char play_mode, short l_count)
{
    SeqStruct *score;

    score = &_ss_score[seq_access_num][seq_num];
    if (start_point == end_point || end_point < start_point) {
        printf("bad address setting!!\n");
        return;
    }

    score->read_pos = start_point;
    score->next_sep_pos = start_point;
    score->loop_start_pos = start_point;
    score->play_pos = end_point;
    _ss_score[seq_access_num][seq_num].flags &= ~0x200;
    _ss_score[seq_access_num][seq_num].flags &= ~0x04;
    score->nrpn_init = l_count;

    if (play_mode == SSPLAY_PLAY) {
        _ss_score[seq_access_num][seq_num].flags |= 0x01;
        _ss_score[seq_access_num][seq_num].flags |= 0x400;
        score->running_status = 1;
        score->loop_flag = 0;
        _SsVmSetSeqVol(seq_access_num | (seq_num << 8), score->voll_save, score->volr_save, 0);
    } else if (play_mode == SSPLAY_PAUSE) {
        _ss_score[seq_access_num][seq_num].flags |= 0x02;
    }
}
