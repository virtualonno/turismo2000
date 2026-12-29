#include "libsnd2_internal.h"

void SsSetTempo(short seq_access_num, short seq_num, short tempo)
{
    SeqStruct *score;

    score = &_ss_score[seq_access_num][seq_num];
    score->tempo_orig = tempo;

    if ((unsigned long)(score->resolution_of_quarter_note * tempo * 10) < (unsigned long)(VBLANK_MINUS * 60)) {
        score->l_count = (unsigned long)(VBLANK_MINUS * 600) / (unsigned long)(score->resolution_of_quarter_note * tempo);
        score->voll = score->l_count;
    } else {
        score->l_count = -1;
        score->voll = (unsigned long)(score->resolution_of_quarter_note * score->tempo_orig * 10) / (unsigned long)(VBLANK_MINUS * 60);
        if (((unsigned long)(score->resolution_of_quarter_note * score->tempo_orig * 10) % (unsigned long)(VBLANK_MINUS * 60)) > (unsigned long)(VBLANK_MINUS * 30)) {
            score->voll++;
        }
    }
    score->volr = score->voll;
}
