#include "libsnd2_internal.h"

void _SsNoteOn(short seq_no, short sep_no, unsigned char note, unsigned char voll)
{
    SeqStruct *score;
    int ch;
    int pan;
    short vol;

    score = &_ss_score[seq_no][sep_no];
    ch = score->fn_idx;
    pan = score->panpot[ch];
    vol = voll;
    if (voll != 0) {
        if ((score->crescendo_time >> ch) & 1) {
            return;
        }
        _SsVmKeyOn(seq_no | (sep_no << 8), (char)score->vab_id,
                   score->programs[ch], note, vol, pan);
    } else {
        _SsVmKeyOff(seq_no | (sep_no << 8), (char)score->vab_id,
                    score->programs[ch], note);
    }
}
