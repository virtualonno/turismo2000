#define _SsVmSetVol _SsVmSetVol_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsVmSetVol

extern void _SsVmSetVol(short seq_sep_no, short vab_id, short prog,
                        unsigned short voll, unsigned short volr);

void _SsContExpression(short seq_no, short sep_no, unsigned char value)
{
    SeqStruct *score;
    unsigned char ch;

    score = &_ss_score[seq_no][sep_no];
    ch = score->fn_idx;
    _SsVmSetProgVol((char)score->vab_id, score->programs[ch], value);
    _SsVmSetVol(seq_no | (sep_no << 8), (char)score->vab_id,
                score->programs[ch], (unsigned short)score->vol[ch],
                score->panpot[ch]);
    score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
}
