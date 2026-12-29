#include "libsnd2_internal.h"

int SsSeqSkip(short seq_access_num, short seq_num, char unit, short count)
{
    SeqStruct *score;
    long target;
    void (*save_noteon)();
    int ret = 0;
    

    score = &_ss_score[seq_access_num][seq_num];

    if (count < 0) {
        return -1;
    }
    if (count == 0) {
        return 0;
    }

    _snd_ev_flag = 1;
    save_noteon = SsFCALL.noteon;
    score->read_pos = score->loop_pos;
    SsFCALL.noteon = (void (*)())dmy_nothing1;

    switch (unit) {
    case SSSKIP_TICK:
        target = score->voll * count;
        break;
    case SSSKIP_NOTE4: {
        long t = score->resolution_of_quarter_note * 10;
        target = count * t;
        break;
    }
    case SSSKIP_NOTE8: {
        long t = score->resolution_of_quarter_note * 5;
        target = count * t;
        break;
    }
    case SSSKIP_BAR:
        if (*(signed char *)&score->rhythm_d == 2) {
            long t = score->resolution_of_quarter_note * 10;
            target = (*(signed char *)&score->rhythm_n) * (count * t);
        } else {
            long t = score->resolution_of_quarter_note * 10;
            target = ((count * t) / (1 << *(signed char *)&score->rhythm_d)) * (*(signed char *)&score->rhythm_n);
        }
        break;
    }

    do {
        while (1) {
            if (_SsGetSeqData(seq_access_num, seq_num) == 1) {
                target = score->voll;
                score->play_pos = 0;
                score->next_delta = score->delta_value;
                score->read_pos = score->loop_pos;
                score->loop_start_pos = score->loop_pos;
                ret = -1;
                break;
            }
            if (score->next_delta != 0) {
                break;
            }
        }
        target -= score->next_delta;
    } while (target > score->voll);

    SsFCALL.noteon = save_noteon;
    _snd_ev_flag = 0;

    return ret;
}
