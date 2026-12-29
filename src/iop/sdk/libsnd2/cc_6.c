#include "libsnd2_internal.h"

void _SsContDataEntry(short seq_no, short sep_no, unsigned char value)
{
    SeqStruct *score;
    ProgAtr prog_atr;
    VagAtr vag_atr;
    int i;
    short ch;
    unsigned short tmp;

    score = &_ss_score[seq_no][sep_no];
    ch = score->fn_idx;
    SsUtGetProgAtr((char)score->vab_id, score->programs[ch], &prog_atr);

    if (score->active_prog == 1 && score->channel == 0) {
        score->nrpn_prog = value;
        score->active_prog = 0;
        score->channel = 1;
        score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
    } else if (score->nrpn_active == 2) {
        if (score->rpn_lsb == 0) {
            for (i = 0; i < prog_atr.tones; i++) {
                SsUtGetVagAtr((char)score->vab_id, score->programs[ch], i, &vag_atr);
                switch (score->rpn_msb) {
                case 0:
                    vag_atr.pbmax = value & 0x7f;
                    vag_atr.pbmin = value & 0x7f;
                    break;
                case 1:
                    if (value < 64) {
                        tmp = ((value * 100) / 8192) * 8192;
                    }
                    if (value > 64 && value <= 127) {
                        tmp = ((value * 100) / 8192) * 8192;
                    } else {
                        tmp = 0;
                    }
                    vag_atr.shift += tmp;
                    break;
                case 2:
                    if (value < 64) {
                        tmp = value * 6400;
                    }
                    if (value >= 64 && value <= 127) {
                        tmp = value * 6400;
                    } else {
                        tmp = 0;
                    }
                    vag_atr.center += tmp;
                    break;
                }
                SsUtSetVagAtr((char)score->vab_id, score->programs[ch], i, &vag_atr);
            }
        }
        score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
        score->nrpn_active = 0;
    } else if (score->nrpn_vab == 2) {
        if (score->nrpn_lsb == 16) {
            SsFCALL.ccentry[score->nrpn_msb]((char)score->vab_id,
                                             score->programs[ch], 0, vag_atr,
                                             score->nrpn_msb, value);
        } else {
            SsFCALL.ccentry[score->nrpn_msb]((char)score->vab_id,
                                             score->programs[ch],
                                             score->nrpn_lsb, vag_atr,
                                             score->nrpn_msb, value);
        }
        score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
        score->nrpn_vab = 0;
    } else {
        score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
    }
}
