#include "iop/libspu2.h"

extern volatile unsigned short *_spu_RXX;
extern unsigned long _spu_core;
extern unsigned long _spu_env;
extern volatile unsigned long _spu_RQmask;
extern volatile unsigned short _spu_RQ[10];

unsigned long _SpuSetAnyVoice(long on_off, unsigned long voice_bit, int reg_lo, int reg_hi)
{
    unsigned long ret;

    if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
        ret = ((unsigned long)(_spu_RQ[(unsigned int)(reg_hi - 0xd0)] & 0xff) << 16) |
              _spu_RQ[(unsigned int)(reg_lo - 0xd0)];
    } else {
        ret = ((unsigned long)(_spu_RXX[(_spu_core << 9) + reg_hi] & 0xff) << 16) |
              _spu_RXX[(_spu_core << 9) + reg_lo];
    }

    switch (on_off) {
    case SPU_ON:
        if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
            _spu_RQ[(unsigned int)(reg_lo - 0xd0)] |= (unsigned short)voice_bit;
            _spu_RQ[(unsigned int)(reg_hi - 0xd0)] |= (unsigned short)((voice_bit >> 16) & 0xff);
            _spu_RQmask |= (1 << ((reg_lo - 0xd2) >> 1));
        } else {
            _spu_RXX[(_spu_core << 9) + reg_lo] |= (unsigned short)voice_bit;
            _spu_RXX[(_spu_core << 9) + reg_hi] |= (unsigned short)((voice_bit >> 16) & 0xff);
        }
        ret |= (voice_bit & SPU_ALLCH);
        break;

    case SPU_OFF:
        if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
            _spu_RQ[(unsigned int)(reg_lo - 0xd0)] &= (unsigned short)~voice_bit;
            _spu_RQ[(unsigned int)(reg_hi - 0xd0)] &= (unsigned short)~((voice_bit >> 16) & 0xff);
            _spu_RQmask |= (1 << ((reg_lo - 0xd2) >> 1));
        } else {
            _spu_RXX[(_spu_core << 9) + reg_lo] &= (unsigned short)~voice_bit;
            _spu_RXX[(_spu_core << 9) + reg_hi] &= (unsigned short)~((voice_bit >> 16) & 0xff);
        }
        ret &= ~(voice_bit & SPU_ALLCH);
        break;

    case SPU_BIT:
        if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
            _spu_RQ[(unsigned int)(reg_lo - 0xd0)] = (unsigned short)voice_bit;
            _spu_RQ[(unsigned int)(reg_hi - 0xd0)] = (unsigned short)((voice_bit >> 16) & 0xff);
            _spu_RQmask |= (1 << ((reg_lo - 0xd2) >> 1));
        } else {
            _spu_RXX[(_spu_core << 9) + reg_lo] = (unsigned short)voice_bit;
            _spu_RXX[(_spu_core << 9) + reg_hi] = (unsigned short)((voice_bit >> 16) & 0xff);
        }
        ret = voice_bit & SPU_ALLCH;
        break;
    }

    return ret & SPU_ALLCH;
}
