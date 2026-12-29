#include "libsnd2_internal.h"

void _SsSndTempo(short sep_no, short seq_no)
{
    SeqStruct *score;

    score = &_ss_score[sep_no][seq_no];
    score->tempo_count--;
    if (score->tempo_count < 0) {
        _ss_score[sep_no][seq_no].flags &= ~0x40;
        _ss_score[sep_no][seq_no].flags &= ~0x80;
        return;
    }

    if (score->vol_r_orig > 0) {
        if ((score->tempo_count % score->vol_r_orig) != 0) {
            return;
        }
        {
            long t;
            if ((unsigned long)score->tempo_orig > (unsigned long)score->tempo_target) {
                t = score->tempo_orig - 1;
                goto set_tempo;
            }
            if ((unsigned long)score->tempo_orig < (unsigned long)score->tempo_target) {
                t = score->tempo_orig + 1;
            set_tempo:
                score->tempo_orig = t;
            }
        }
    } else {
        if ((unsigned long)score->tempo_orig > (unsigned long)score->tempo_target) {
            score->tempo_orig += score->vol_r_orig;
            if ((unsigned long)score->tempo_orig < (unsigned long)score->tempo_target) {
                score->tempo_orig = score->tempo_target;
            }
        } else if ((unsigned long)score->tempo_orig < (unsigned long)score->tempo_target) {
            score->tempo_orig -= score->vol_r_orig;
            if ((unsigned long)score->tempo_orig > (unsigned long)score->tempo_target) {
                score->tempo_orig = score->tempo_target;
            }
        }
    }

    score->voll = (unsigned long)(score->resolution_of_quarter_note * score->tempo_orig * 10)
                  / (unsigned long)(VBLANK_MINUS * 60);
    if (score->voll <= 0) {
        score->voll = 1;
    }

    if (score->tempo_count == 0 || score->tempo_orig == score->tempo_target) {
        _ss_score[sep_no][seq_no].flags &= ~0x40;
        _ss_score[sep_no][seq_no].flags &= ~0x80;
    }
}
