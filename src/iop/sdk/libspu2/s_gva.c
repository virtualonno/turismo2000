#include "iop/libspu2.h"

extern volatile unsigned short *_spu_RXX;
extern unsigned long _spu_core;
extern unsigned short _spu_voice_centerNote[2][24];
extern unsigned long _spu_MGFgetRXX2(long offset);
extern long _spu_pitch2note(unsigned short center_note, unsigned short center_fine,
                            unsigned short pitch);

void SpuGetVoiceAttr(SpuVoiceAttr *arg)
{
    int i;
    int ch = -1;
    int v;
    unsigned short voll, volr;
    short volmodel, volmoder;
    unsigned short adsr1, adsr2;
    long note;
    unsigned long tv;

    for (i = 0; i < 24; i++) {
        if (arg->voice & (1 << i)) {
            ch = i;
            break;
        }
    }
    if (ch == -1) {
        return;
    }

    v = ch << 3;
    voll = _spu_RXX[(_spu_core << 9) + v + 0];
    volr = _spu_RXX[(_spu_core << 9) + v + 1];

    volmodel = SPU_VOICE_DIRECT;
    if (voll & 0x8000) {
        switch (voll & 0xf000) {
        case 0x8000: volmodel = SPU_VOICE_LINEARIncN; break;
        case 0x9000: volmodel = SPU_VOICE_LINEARIncR; break;
        case 0xa000: volmodel = SPU_VOICE_LINEARDecN; break;
        case 0xb000: volmodel = SPU_VOICE_LINEARDecR; break;
        case 0xc000: volmodel = SPU_VOICE_EXPIncN;    break;
        case 0xd000: volmodel = SPU_VOICE_EXPIncR;    break;
        case 0xe000:
        case 0xf000: volmodel = SPU_VOICE_EXPDec;     break;
        default: break;
        }
        voll &= 0x0fff;
    }

    volmoder = SPU_VOICE_DIRECT;
    if (volr & 0x8000) {
        switch (volr & 0xf000) {
        case 0x8000: volmoder = SPU_VOICE_LINEARIncN; break;
        case 0x9000: volmoder = SPU_VOICE_LINEARIncR; break;
        case 0xa000: volmoder = SPU_VOICE_LINEARDecN; break;
        case 0xb000: volmoder = SPU_VOICE_LINEARDecR; break;
        case 0xc000: volmoder = SPU_VOICE_EXPIncN;    break;
        case 0xd000: volmoder = SPU_VOICE_EXPIncR;    break;
        case 0xe000:
        case 0xf000: volmoder = SPU_VOICE_EXPDec;     break;
        default: break;
        }
        volr &= 0x0fff;
    }

    tv = voll;
    if (tv >= 0x4000) {
        unsigned long sub = 0x8000;
        arg->volume.left = (short)(tv - sub);
    } else {
        arg->volume.left = voll;
    }
    tv = volr;
    if (tv >= 0x4000) {
        unsigned long sub = 0x8000;
        arg->volume.right = (short)(tv - sub);
    } else {
        arg->volume.right = volr;
    }

    arg->volmode.left = volmodel;
    arg->volmode.right = volmoder;

    arg->volumex.left = _spu_RXX[(_spu_core << 9) + v + 6];
    arg->volumex.right = _spu_RXX[(_spu_core << 9) + v + 7];
    arg->pitch = _spu_RXX[(_spu_core << 9) + v + 2];

    note = _spu_pitch2note(_spu_voice_centerNote[_spu_core][ch] >> 8,
                           _spu_voice_centerNote[_spu_core][ch] & 0xff,
                           arg->pitch);
    if (note >= 0) {
        arg->note = note;
    } else {
        arg->note = 0;
    }

    arg->sample_note = _spu_voice_centerNote[_spu_core][ch];
    arg->envx = _spu_RXX[(_spu_core << 9) + v + 5];

    arg->addr = _spu_MGFgetRXX2(0xe0);
    arg->loop_addr = _spu_MGFgetRXX2(0xe2);

    adsr1 = _spu_RXX[(_spu_core << 9) + v + 3];
    adsr2 = _spu_RXX[(_spu_core << 9) + v + 4];

    if (adsr1 & 0x8000) {
        arg->a_mode = SPU_VOICE_EXPIncN;
    } else {
        arg->a_mode = SPU_VOICE_LINEARIncN;
    }

    if ((adsr2 & 0xe000) == 0xc000) {
        arg->s_mode = SPU_VOICE_EXPDec;
    } else if ((adsr2 & 0xe000) == 0x8000) {
        arg->s_mode = SPU_VOICE_EXPIncN;
    } else if ((adsr2 & 0xe000) == 0x4000) {
        arg->s_mode = SPU_VOICE_LINEARDecN;
    } else {
        arg->s_mode = SPU_VOICE_LINEARIncN;
    }

    if (adsr2 & 0x0020) {
        arg->r_mode = SPU_VOICE_EXPDec;
    } else {
        arg->r_mode = SPU_VOICE_LINEARDecN;
    }

    arg->ar = (adsr1 >> 8) & 0x3f;
    arg->dr = (adsr1 & 0xf0) >> 4;
    arg->sr = (adsr2 >> 6) & 0x7f;
    arg->rr = adsr2 & 0x1f;
    arg->sl = adsr1 & 0x0f;
    arg->adsr1 = adsr1;
    arg->adsr2 = adsr2;
}
