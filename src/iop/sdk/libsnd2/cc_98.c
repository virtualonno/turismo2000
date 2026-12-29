#include "libsnd2_internal.h"

void _SsContNrpn1(short seq_no, short sep_no, unsigned char value)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    if (score->nrpn_lsb == 40) {
        if (_SsMarkCallback[seq_no][sep_no] != 0) {
            _SsMarkCallback[seq_no][sep_no](seq_no, sep_no, value);
        }
    }
    if (score->nrpn_lsb != 30 && score->nrpn_lsb != 20 && score->nrpn_lsb != 40) {
        score->nrpn_msb = value;
        score->active_prog = 0;
        score->nrpn_vab++;
    }
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
