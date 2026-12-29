#include "libsnd2_internal.h"

extern int printf(const char *fmt, ...);

int _SsInitSoundSeq(short seq_no, short vab_id, unsigned char *addr)
{
    SeqStruct *score;
    int i;
    unsigned char ver;
    unsigned char res0, res1;
    unsigned char tb0, tb1, tb2;
    long tempo;
    long delta;

    score = _ss_score[seq_no];
    score->vab_id = vab_id;
    score->resolution_of_quarter_note = 0;
    score->rpn_msb = 0;
    score->rpn_lsb = 0;
    score->nrpn_active = 0;
    score->nrpn_msb = 0;
    score->nrpn_lsb = 0;
    score->nrpn_vab = 0;
    score->fn_idx = 0;
    score->delta_value = 0;
    score->channel_mute = 0;
    score->tempo = 0;
    score->volr = 0;
    score->loop_flag = 0;
    score->nrpn_init = 1;
    score->running_status = 0;
    score->next_delta = 0;
    score->active_prog = 0;
    score->nrpn_prog = 0;
    score->channel = 0;
    score->is_rpn = 0;
    score->crescendo_time = 0;
    score->rhythm_n = 0;
    score->rhythm_d = 0;
    for (i = 0; i < 16; i++) {
        score->programs[i] = i;
        score->panpot[i] = 64;
        score->vol[i] = 127;
    }
    score->l_count = 1;

    score->read_pos = addr;
    if (*score->read_pos == 'S' || *score->read_pos == 'p') {
        score->read_pos += 7;
        ver = *score->read_pos++;
        if (ver != 1) {
            printf("This is not SEQ Data.\n");
            return -1;
        }
    } else {
        printf("This is an old SEQ Data Format.\n");
        return 0;
    }

    res0 = *score->read_pos++;
    res1 = *score->read_pos++;
    score->resolution_of_quarter_note = (res0 << 8) | res1;

    tb0 = *score->read_pos++;
    tb1 = *score->read_pos++;
    tb2 = *score->read_pos++;
    tempo = (tb0 << 16) | (tb1 << 8) | tb2;
    score->tempo = tempo;
    if (60000000 % tempo > tempo / 2) {
        score->tempo = 60000000 / tempo + 1;
    } else {
        score->tempo = 60000000 / tempo;
    }

    score->tempo_orig = score->tempo;
    score->rhythm_n = *score->read_pos++;
    score->rhythm_d = *score->read_pos++;

    delta = _SsReadDeltaValue(seq_no, 0);
    score->delta_value = delta;
    score->next_delta = delta;
    score->play_pos = 0;
    score->loop_pos = score->read_pos;
    score->next_sep_pos = score->read_pos;
    score->loop_start_pos = score->read_pos;

    if ((unsigned long)(score->resolution_of_quarter_note * score->tempo * 10) <
        (unsigned long)(VBLANK_MINUS * 60)) {
        score->l_count = (unsigned long)(VBLANK_MINUS * 600) /
                         (unsigned long)(score->resolution_of_quarter_note * score->tempo);
        score->voll = score->l_count;
    } else {
        score->l_count = -1;
        score->voll = (unsigned long)(score->resolution_of_quarter_note * score->tempo * 10) /
                      (unsigned long)(VBLANK_MINUS * 60);
        if ((unsigned long)(score->resolution_of_quarter_note * score->tempo * 10) %
            (unsigned long)(VBLANK_MINUS * 60) > (unsigned long)(VBLANK_MINUS * 30)) {
            score->voll++;
        }
    }
    score->volr = score->voll;
    return 0;
}
