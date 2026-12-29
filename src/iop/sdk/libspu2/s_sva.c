#include "libspu2_internal.h"

static void _spu_wait(void)
{
    volatile long i;
    volatile long j;

    j = 1;
    for (i = 0; i < 2; i++) {
        j *= 13;
    }
}

void SpuSetVoiceAttr(SpuVoiceAttr *arg)
{
    unsigned long mask;
    int all;
    int i;
    int v;
    int a;
    unsigned short tmp;
    unsigned short val;
    unsigned short mode;
    unsigned short reg;

    mask = arg->mask;
    all = (mask == 0);

    for (i = 0; i < 24; i++) {
        if (!(arg->voice & (1 << i))) {
            continue;
        }

        v = i << 3;
        a = i * 6;

        if (all || (mask & SPU_VOICE_PITCH)) {
            _spu_RXX[(_spu_core << 9) + v + 2] = arg->pitch;
        }

        if (all || (mask & SPU_VOICE_SAMPLE_NOTE)) {
            _spu_voice_centerNote[_spu_core][i] = arg->sample_note;
        }

        if (all || (mask & SPU_VOICE_NOTE)) {
            unsigned short cn = _spu_voice_centerNote[_spu_core][i];
            unsigned short note = arg->note;
            _spu_RXX[(_spu_core << 9) + v + 2] =
                _spu_note2pitch(cn >> 8, cn & 0xff, note >> 8, note & 0xff);
        }

        if (all || (mask & SPU_VOICE_VOLL)) {
            unsigned short vol = arg->volume.left & 0x7fff;
            unsigned short vmode = 0;

            if (all || (mask & SPU_VOICE_VOLMODEL)) {
                switch (arg->volmode.left) {
                case SPU_VOICE_LINEARIncN: vmode = 0x8000; break;
                case SPU_VOICE_LINEARIncR: vmode = 0x9000; break;
                case SPU_VOICE_LINEARDecN: vmode = 0xa000; break;
                case SPU_VOICE_LINEARDecR: vmode = 0xb000; break;
                case SPU_VOICE_EXPIncN:    vmode = 0xc000; break;
                case SPU_VOICE_EXPIncR:    vmode = 0xd000; break;
                case SPU_VOICE_EXPDec:     vmode = 0xe000; break;
                default: break;
                }
            }

            if (vmode != 0) {
                if (arg->volume.left > 127) {
                    vol = 127;
                } else if (arg->volume.left < 0) {
                    vol = 0;
                }
            }

            _spu_RXX[(_spu_core << 9) + v + 0] = vol | vmode;
        }

        if (all || (mask & SPU_VOICE_VOLR)) {
            unsigned short vol = arg->volume.right & 0x7fff;
            unsigned short vmode = 0;

            if (all || (mask & SPU_VOICE_VOLMODER)) {
                switch (arg->volmode.right) {
                case SPU_VOICE_LINEARIncN: vmode = 0x8000; break;
                case SPU_VOICE_LINEARIncR: vmode = 0x9000; break;
                case SPU_VOICE_LINEARDecN: vmode = 0xa000; break;
                case SPU_VOICE_LINEARDecR: vmode = 0xb000; break;
                case SPU_VOICE_EXPIncN:    vmode = 0xc000; break;
                case SPU_VOICE_EXPIncR:    vmode = 0xd000; break;
                case SPU_VOICE_EXPDec:     vmode = 0xe000; break;
                default: break;
                }
            }

            if (vmode != 0) {
                if (arg->volume.right > 127) {
                    vol = 127;
                } else if (arg->volume.right < 0) {
                    vol = 0;
                }
            }

            _spu_RXX[(_spu_core << 9) + v + 1] = vol | vmode;
        }

        if (all || (mask & SPU_VOICE_WDSA)) {
            _spu_FsetRXX(a + 0xe0, (arg->addr >> 4) << 4, 1);
        }

        if (all || (mask & SPU_VOICE_LSAX)) {
            _spu_FsetRXX(a + 0xe2, (arg->loop_addr >> 4) << 4, 1);
        }

        if (all || (mask & SPU_VOICE_ADSR_ADSR1)) {
            _spu_RXX[(_spu_core << 9) + v + 3] = arg->adsr1;
        }

        if (all || (mask & SPU_VOICE_ADSR_ADSR2)) {
            _spu_RXX[(_spu_core << 9) + v + 4] = arg->adsr2;
        }

        if (all || (mask & SPU_VOICE_ADSR_AR)) {
            val = arg->ar;
            if (val > 127) {
                val = 127;
            }
            mode = 0;
            if (all || (mask & SPU_VOICE_ADSR_AMODE)) {
                if (arg->a_mode == SPU_VOICE_EXPIncN) {
                    mode = 0x80;
                }
            }
            reg = _spu_RXX[(_spu_core << 9) + v + 3];
            _spu_RXX[(_spu_core << 9) + v + 3] = (reg & 0x00ff) | ((val | mode) << 8);
        }

        if (all || (mask & SPU_VOICE_ADSR_DR)) {
            val = arg->dr;
            if (val > 15) {
                val = 15;
            }
            reg = _spu_RXX[(_spu_core << 9) + v + 3];
            _spu_RXX[(_spu_core << 9) + v + 3] = (reg & 0xff0f) | (val << 4);
        }

        if (all || (mask & SPU_VOICE_ADSR_SR)) {
            val = arg->sr;
            if (val > 127) {
                val = 127;
            }
            mode = 0x100;
            if (all || (mask & SPU_VOICE_ADSR_SMODE)) {
                switch (arg->s_mode) {
                case SPU_VOICE_LINEARIncN: mode = 0x000; break;
                case SPU_VOICE_EXPIncN:    mode = 0x200; break;
                case SPU_VOICE_EXPDec:     mode = 0x300; break;
                default: break;
                }
            }
            reg = _spu_RXX[(_spu_core << 9) + v + 4];
            _spu_RXX[(_spu_core << 9) + v + 4] = (reg & 0x003f) | ((val | mode) << 6);
        }

        if (all || (mask & SPU_VOICE_ADSR_RR)) {
            val = arg->rr;
            if (val > 31) {
                val = 31;
            }
            mode = 0;
            if (all || (mask & SPU_VOICE_ADSR_RMODE)) {
                switch (arg->r_mode) {
                case SPU_VOICE_LINEARDecN: break;
                case SPU_VOICE_EXPDec:     mode = 0x20; break;
                default: break;
                }
            }
            reg = _spu_RXX[(_spu_core << 9) + v + 4];
            _spu_RXX[(_spu_core << 9) + v + 4] = (reg & 0xffc0) | (val | mode);
        }

        if (all || (mask & SPU_VOICE_ADSR_SL)) {
            val = arg->sl;
            if (val > 15) {
                val = 15;
            }
            reg = _spu_RXX[(_spu_core << 9) + v + 3];
            tmp = reg & 0xfff0;
            _spu_RXX[(_spu_core << 9) + v + 3] = tmp | val;
        }
    }

    _spu_wait();
}
