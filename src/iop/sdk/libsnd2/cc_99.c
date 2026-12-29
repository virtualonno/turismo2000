#include "libsnd2_internal.h"

void _SsContNrpn2(short seq_no, short sep_no, unsigned char value)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    switch (value) {
    case 20:
        score->nrpn_lsb = value;
        score->active_prog = 1;
        score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
        score->next_sep_pos = score->read_pos;
        break;
    case 30:
        score->nrpn_lsb = value;
        if (score->nrpn_prog == 0) {
            score->channel = 0;
            score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
        } else if (score->nrpn_prog < 127) {
            score->nrpn_prog--;
            score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
            if (score->nrpn_prog != 0) {
                score->read_pos = score->next_sep_pos;
            } else {
                score->channel = 0;
            }
        } else {
            _SsReadDeltaValue(seq_no, sep_no);
            score->next_delta = 0;
            score->read_pos = score->next_sep_pos;
        }
        break;
    default:
        score->nrpn_lsb = value;
        score->nrpn_vab++;
        score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
        break;
    }
}
