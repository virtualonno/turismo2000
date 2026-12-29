#define _SsClose _SsClose_header_decl
#define _SsVmSetSeqVol _SsVmSetSeqVol_header_decl
#include "libsnd2_internal.h"
#undef _SsClose
#undef _SsVmSetSeqVol

extern void _SsVmSetSeqVol(short seq_sep_no, unsigned short voll, unsigned short volr, short l_r);

static void _SsClose(short sep_no)
{
    int i;

    _SsVmSetSeqVol(sep_no, 0, 0, 1);
    _SsVmSeqKeyOff(sep_no);
    _snd_openflag &= ~(1 << sep_no);

    for (i = 0; i < _snd_seq_t_max; i++) {
        _ss_score[sep_no][i].flags = 0;
        *(char *)&_ss_score[sep_no][i].play_mode_byte = -1;
        _ss_score[sep_no][i].loop_count_byte = 0;
        _ss_score[sep_no][i].next_seq = 0;
        _ss_score[sep_no][i].next_sep = 0;
        _ss_score[sep_no][i].tempo_delta = 0;
        _ss_score[sep_no][i].tempo_acc = 0;
        _ss_score[sep_no][i].vol_l_orig = 0;
        _ss_score[sep_no][i].tempo_target = 0;
        _ss_score[sep_no][i].tempo_count = 0;
        _ss_score[sep_no][i].tempo_time = 0;
        _ss_score[sep_no][i].vol_r_orig = 0;
        _ss_score[sep_no][i].voll_save = 127;
        _ss_score[sep_no][i].volr_save = 127;
    }
}

void SsSeqClose(short seq_access_num)
{
    _SsClose(seq_access_num);
}

void SsSepClose(short sep_access_num)
{
    _SsClose(sep_access_num);
}
