#include "iop/libspu2.h"

extern volatile unsigned short *_spu_RXX;
extern unsigned long _spu_core;
extern unsigned long _spu_env;
extern volatile unsigned long _spu_RQmask;
extern volatile unsigned long _spu_RQvoice;
extern unsigned long _spu_keystat[2];
extern volatile unsigned short _spu_RQ[10];

void SpuSetKey(long on_off, unsigned long voice_bit)
{
    unsigned long lo;
    unsigned long hi;

    voice_bit &= SPU_ALLCH;
    lo = voice_bit;
    hi = voice_bit >> 16;

    switch (on_off) {
    case SPU_ON:
        if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
            _spu_RQ[0] = lo;
            _spu_RQ[1] = hi;
            _spu_RQmask |= SPU_EVENT_KEY;
            _spu_RQvoice |= voice_bit;
            if (_spu_RQ[2] & lo) {
                _spu_RQ[2] &= ~lo;
            }
            if (_spu_RQ[3] & hi) {
                _spu_RQ[3] &= ~hi;
            }
        } else {
            _spu_RXX[(_spu_core << 9) + 0xd0] = lo;
            _spu_RXX[(_spu_core << 9) + 0xd1] = hi;
            _spu_keystat[_spu_core] |= voice_bit;
        }
        break;
    case SPU_OFF:
        if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
            _spu_RQ[2] = lo;
            _spu_RQ[3] = hi;
            _spu_RQmask |= SPU_EVENT_KEY;
            _spu_RQvoice &= ~voice_bit;
            if (_spu_RQ[0] & lo) {
                _spu_RQ[0] &= ~lo;
            }
            if (_spu_RQ[1] & hi) {
                _spu_RQ[1] &= ~hi;
            }
        } else {
            _spu_RXX[(_spu_core << 9) + 0xd2] = lo;
            _spu_RXX[(_spu_core << 9) + 0xd3] = hi;
            _spu_keystat[_spu_core] &= ~voice_bit;
        }
        break;
    default:
        break;
    }
}
