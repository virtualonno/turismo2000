#include "libsnd2_internal.h"

void _SsSndStop(short sep_no, short seq_no)
{
    SeqStruct *score;
    int i;

    score = &_ss_score[sep_no][seq_no];
    _ss_score[sep_no][seq_no].flags &= ~0x01;
    _ss_score[sep_no][seq_no].flags &= ~0x02;
    _ss_score[sep_no][seq_no].flags &= ~0x08;
    _ss_score[sep_no][seq_no].flags &= ~0x400;
    _ss_score[sep_no][seq_no].flags |= 0x04;

    _SsVmSeqKeyOff(sep_no | (seq_no << 8));
    _SsVmDamperOff();

    score->running_status = 0;
    score->channel_mute = 0;
    score->active_prog = 0;
    score->rpn_msb = 0;
    score->rpn_lsb = 0;
    score->nrpn_active = 0;
    score->nrpn_msb = 0;
    score->nrpn_lsb = 0;
    score->nrpn_vab = 0;
    score->fn_idx = 0;
    score->loop_flag = 0;
    score->active_prog = 0;
    score->nrpn_prog = 0;
    score->channel = 0;
    score->is_rpn = 0;

    score->next_delta = score->delta_value;
    score->tempo_orig = score->tempo;
    score->voll = score->volr;
    score->read_pos = score->loop_pos;
    score->next_sep_pos = score->loop_pos;

    for (i = 0; i < 16; i++) {
        score->programs[i] = i;
        score->panpot[i] = 64;
        score->vol[i] = 127;
    }

    score->vol_target = 127;
    score->vol_cur = 127;
}

void SsSeqStop(short seq_access_num)
{
    _SsSndStop(seq_access_num, 0);
}

void SsSepStop(short sep_access_num, short seq_num)
{
    _SsSndStop(sep_access_num, seq_num);
}
