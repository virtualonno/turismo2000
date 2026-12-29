#define _SsSeqGetEof _SsSeqGetEof_decl_mismatch
#include "libsnd2_internal.h"
#undef _SsSeqGetEof

extern void _SsSeqGetEof(short sep_no, short seq_no, unsigned char ev);

void _SsSeqPlay(short seq_no, short sep_no)
{
    SeqStruct *score;
    long diff;

    score = &_ss_score[seq_no][sep_no];
    if (score->next_delta - score->voll > 0) {
        if (score->l_count > 0) {
            score->l_count--;
        } else if (score->l_count == 0) {
            score->l_count = score->voll;
            score->next_delta--;
        } else {
            score->next_delta -= score->voll;
        }
    } else if (score->next_delta <= score->voll) {
        diff = score->next_delta;
        while (1) {
            _SsGetSeqData(seq_no, sep_no);
            if (score->next_delta != 0) {
                diff += score->next_delta;
                if (diff >= score->voll) {
                    break;
                }
            }
        }
        score->next_delta = diff - score->voll;
    }
}

void _SsSeqGetEof(short seq_no, short sep_no, unsigned char ev)
{
    SeqStruct *score;

    score = &_ss_score[seq_no][sep_no];
    score->loop_flag++;
    if ((char)score->nrpn_init == 0) {
        score->channel_mute = 0;
        score->active_prog = 0;
        score->next_delta = 0;
        if (_ss_score[seq_no][sep_no].flags & 0x400) {
            score->read_pos = score->loop_start_pos;
        } else {
            score->read_pos = score->loop_pos;
        }
    } else if ((char)score->loop_flag < (char)score->nrpn_init) {
        score->channel_mute = 0;
        score->active_prog = 0;
        score->next_delta = 0;
        if (_ss_score[seq_no][sep_no].flags & 0x400) {
            score->read_pos = score->loop_start_pos;
            score->next_sep_pos = score->loop_start_pos;
        } else {
            score->read_pos = score->loop_pos;
            score->next_sep_pos = score->loop_pos;
        }
    } else {
        _ss_score[seq_no][sep_no].flags &= ~0x1;
        _ss_score[seq_no][sep_no].flags &= ~0x8;
        _ss_score[seq_no][sep_no].flags &= ~0x2;
        _ss_score[seq_no][sep_no].flags |= 0x200;
        _ss_score[seq_no][sep_no].flags |= 0x4;
        score->running_status = 0;
        if (_ss_score[seq_no][sep_no].flags & 0x400) {
            score->next_sep_pos = score->loop_start_pos;
        } else {
            score->next_sep_pos = score->loop_pos;
        }
        if ((char)score->play_mode_byte != -1) {
            score->running_status = 0;
            _SsSndNextSep((char)score->play_mode_byte, (char)score->loop_count_byte);
            _SsVmSeqKeyOff(seq_no | (sep_no << 8));
        }
        _SsVmSeqKeyOff(seq_no | (sep_no << 8));
        score->next_delta = score->voll;
    }
}

int _SsGetSeqData(short seq_no, short sep_no)
{
    SeqStruct *score;
    unsigned char data;
    int status;
    unsigned char note;
    unsigned char vel;
    unsigned char ev;
    int ret;

    score = &_ss_score[seq_no][sep_no];
    data = *score->read_pos++;
    ret = 0;
    if ((_ss_score[seq_no][sep_no].flags & 0x401) == 0x401) {
        if (score->read_pos == score->play_pos + 1) {
            _SsSeqGetEof(seq_no, sep_no, score->play_pos[1]);
            return -1;
        }
    }
    if (data & 0x80) {
        score->fn_idx = data & 0x0f;
        status = data & 0xf0;
        switch (status) {
        case 0x90:
            score->is_rpn = status;
            note = *score->read_pos++;
            vel = *score->read_pos++;
            score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
            SsFCALL.noteon(seq_no, sep_no, note, vel);
            break;
        case 0xb0:
            score->is_rpn = status;
            ev = *score->read_pos++;
            SsFCALL.control[CC_NUMBER](seq_no, sep_no, ev);
            break;
        case 0xc0:
            score->is_rpn = status;
            ev = *score->read_pos++;
            SsFCALL.programchange(seq_no, sep_no, ev);
            break;
        case 0xe0:
            score->is_rpn = status;
            score->read_pos++;
            SsFCALL.pitchbend(seq_no, sep_no);
            break;
        case 0xf0:
            score->is_rpn = 0xff;
            ev = *score->read_pos++;
            if (ev == 0x2f) {
                ret = 1;
                _SsSeqGetEof(seq_no, sep_no, ev);
            } else {
                SsFCALL.metaevent(seq_no, sep_no, ev);
            }
            break;
        }
    } else {
        switch (score->is_rpn) {
        case 0x90:
            vel = *score->read_pos++;
            score->next_delta = _SsReadDeltaValue(seq_no, sep_no);
            SsFCALL.noteon(seq_no, sep_no, data, vel);
            break;
        case 0xb0:
            SsFCALL.control[CC_NUMBER](seq_no, sep_no, data);
            break;
        case 0xc0:
            SsFCALL.programchange(seq_no, sep_no, data);
            break;
        case 0xe0:
            SsFCALL.pitchbend(seq_no, sep_no);
            break;
        case 0xff:
            if (data == 0x2f) {
                ret = 1;
                _SsSeqGetEof(seq_no, sep_no, data);
            } else {
                SsFCALL.metaevent(seq_no, sep_no, data);
            }
            break;
        }
    }
    return ret;
}
