#include "libsnd2_internal.h"

void _SsGetMetaEvent(short seq_no, short sep_no, unsigned char ev)
{
    SeqStruct *score;
    unsigned char b0;
    unsigned char b1;
    unsigned char b2;
    long tempo;

    score = &_ss_score[seq_no][sep_no];
    b0 = *score->read_pos++;
    b1 = *score->read_pos++;
    b2 = *score->read_pos++;
    tempo = (b0 << 16) | (b1 << 8) | b2;
    score->tempo_orig = 60000000 / tempo;

    if ((unsigned long)(score->resolution_of_quarter_note * score->tempo_orig * 10) <
        (unsigned long)(VBLANK_MINUS * 60)) {
        score->l_count = (unsigned long)(VBLANK_MINUS * 600) /
                         (unsigned long)(score->resolution_of_quarter_note * score->tempo_orig);
        score->voll = score->l_count;
    } else {
        score->l_count = -1;
        score->voll = (unsigned long)(score->resolution_of_quarter_note * score->tempo_orig * 10) /
                      (unsigned long)(VBLANK_MINUS * 60);
        if ((unsigned long)(score->resolution_of_quarter_note * score->tempo_orig * 10) %
            (unsigned long)(VBLANK_MINUS * 60) > (unsigned long)(VBLANK_MINUS * 30)) {
            score->voll++;
        }
    }
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
