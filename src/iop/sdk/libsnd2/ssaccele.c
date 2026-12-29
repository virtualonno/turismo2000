#include "libsnd2_internal.h"

void _SsSndSetAccele(short sep_no, short seq_no, long tempo, long v_time)
{
    SeqStruct *score;

    score = &_ss_score[sep_no][seq_no];
    if ((score->flags & 0x01) == 0) {
        return;
    }
    if ((score->flags & 0x02) != 0) {
        return;
    }
    if (tempo == score->tempo_orig) {
        return;
    }

    score->tempo_count = v_time;
    score->tempo_time = v_time;
    score->tempo_target = tempo;

    if (((tempo - score->tempo_orig) >= 0 ? (tempo - score->tempo_orig) : (score->tempo_orig - tempo)) < score->tempo_count) {
        score->vol_r_orig = score->tempo_count /
            ((tempo - score->tempo_orig) >= 0 ? (tempo - score->tempo_orig) : (score->tempo_orig - tempo));
    } else {
        score->vol_r_orig = ~(((tempo - score->tempo_orig) >= 0
                                   ? (tempo - score->tempo_orig)
                                   : (score->tempo_orig - tempo))
                              / score->tempo_count);
    }

    _ss_score[sep_no][seq_no].flags |= 0x40;
    _ss_score[sep_no][seq_no].flags &= ~0x80;
}

void SsSeqSetAccelerando(short seq_access_num, long tempo, long v_time)
{
    _SsSndSetAccele(seq_access_num, 0, tempo, v_time);
}

void SsSepSetAccelerando(short sep_access_num, short seq_num, long tempo, long v_time)
{
    _SsSndSetAccele(sep_access_num, seq_num, tempo, v_time);
}
