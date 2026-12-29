#include "libsnd2_internal.h"

void SsSetTableSize(char *table, short s_max, short t_max)
{
    int i;
    int j;

    _snd_seq_s_max = s_max;
    _snd_seq_t_max = t_max;

    for (i = 0; i < s_max; i++) {
        _ss_score[i] = (SeqStruct *)table + (i * t_max);
    }

    for (i = s_max; i < 32; i++) {
        _snd_openflag |= (1 << i);
    }

    for (i = 0; i < _snd_seq_s_max; i++) {
        for (j = 0; j < _snd_seq_t_max; j++) {
            _ss_score[i][j].flags = 0;
            *(char *)&_ss_score[i][j].play_mode_byte = -1;
            _ss_score[i][j].loop_count_byte = 0;
            _ss_score[i][j].next_seq = 0;
            _ss_score[i][j].next_sep = 0;
            _ss_score[i][j].tempo_delta = 0;
            _ss_score[i][j].tempo_acc = 0;
            _ss_score[i][j].vol_l_orig = 0;
            _ss_score[i][j].tempo_target = 0;
            _ss_score[i][j].tempo_count = 0;
            _ss_score[i][j].tempo_time = 0;
            _ss_score[i][j].vol_r_orig = 0;
            _ss_score[i][j].voll_save = 127;
            _ss_score[i][j].volr_save = 127;
            _ss_score[i][j].vol_target = 127;
            _ss_score[i][j].vol_cur = 127;
        }
    }
}
