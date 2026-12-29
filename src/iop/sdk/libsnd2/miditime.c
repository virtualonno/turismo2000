#include "libsnd2_internal.h"

long _SsReadDeltaValue(short seq_no, short sep_no)
{
    SeqStruct *score;
    unsigned long val;
    unsigned char c;
    long res;

    score = &_ss_score[seq_no][sep_no];
    val = *score->read_pos++;
    if (val == 0) {
        return 0;
    }
    if (val & 0x80) {
        val &= 0x7f;
        do {
            c = *score->read_pos++;
            val = (val << 7) + (c & 0x7f);
        } while (c & 0x80);
    }
    res = val * 10;
    score->channel_mute += res;
    return res;
}
