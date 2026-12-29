#define _SsInitSoundSep _SsInitSoundSep_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsInitSoundSep

extern int printf(const char *fmt, ...);

long _SsInitSoundSep(short seq_no, short sep_no, short vab_id, unsigned char *addr)
{
    SeqStruct *score;
    int i;
    long offset;
    long sep_size;
    unsigned char ver;
    unsigned char b0, b1, b2, b3, b4;
    long tempo;
    long delta;

    offset = 0;
    score = &_ss_score[seq_no][sep_no];
    score->nrpn_init = 1;
    score->channel = 0;
    score->is_rpn = 0;
    score->fn_idx = 0;
    score->rpn_msb = 0;
    score->rpn_lsb = 0;
    score->nrpn_msb = 0;
    score->nrpn_lsb = 0;
    score->active_prog = 0;
    score->nrpn_prog = 0;
    score->nrpn_active = 0;
    score->nrpn_vab = 0;
    score->running_status = 0;
    score->loop_flag = 0;
    score->l_count = 1;
    score->resolution_of_quarter_note = 0;
    score->vab_id = vab_id;
    score->volr = 0;
    score->delta_value = 0;
    score->channel_mute = 0;
    score->tempo = 0;
    score->next_delta = 0;
    score->crescendo_time = 0;
    score->rhythm_n = 0;
    score->rhythm_d = 0;
    for (i = 0; i < 16; i++) {
        score->panpot[i] = 64;
        score->programs[i] = i;
        score->vol[i] = 127;
    }

    score->read_pos = addr;
    if (sep_no == 0) {
        if (*score->read_pos == 'S' || *score->read_pos == 'p') {
            score->read_pos += 5;
            ver = *score->read_pos++;
            if (ver != 0) {
                printf("This is not SEP Data.\n");
                return -1;
            }
            score->read_pos += 2;
            offset += 8;
        }
    } else {
        score->read_pos += 2;
        offset += 2;
    }

    b0 = *score->read_pos++;
    b1 = *score->read_pos++;
    score->resolution_of_quarter_note = (b0 << 8) | b1;

    b2 = *score->read_pos++;
    b3 = *score->read_pos++;
    b4 = *score->read_pos++;
    tempo = (b2 << 16) | (b3 << 8) | b4;
    score->tempo = tempo;
    offset += 5;
    if (60000000 % tempo > tempo / 2) {
        score->tempo = 60000000 / tempo + 1;
    } else {
        score->tempo = 60000000 / tempo;
    }

    score->tempo_orig = score->tempo;
    score->rhythm_n = *score->read_pos++;
    score->rhythm_d = *score->read_pos++;

    b0 = *score->read_pos++;
    b1 = *score->read_pos++;
    b2 = *score->read_pos++;
    b3 = *score->read_pos++;
    sep_size = (b0 << 24) + (b1 << 16) + (b2 << 8) + b3;

    delta = _SsReadDeltaValue(seq_no, sep_no);
    score->delta_value = delta;
    score->next_delta = delta;
    score->play_pos = 0;
    score->loop_pos = score->read_pos;
    score->next_sep_pos = score->read_pos;
    score->loop_start_pos = score->read_pos;
    offset += 6;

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
    return offset + sep_size;
}
