#include "iop/libspu2.h"

extern volatile unsigned short *_spu_RXX;
extern unsigned long _spu_core;
extern volatile unsigned long _spu_RQmask;
extern unsigned long _spu_RQvoice;
extern unsigned long _spu_keystat[2];
extern unsigned long _spu_env;
extern volatile unsigned short _spu_RQ[10];

unsigned long SpuFlush(unsigned long ev)
{
    unsigned long done = 0;
    unsigned long all = ev;
    int i;

    if (ev == SPU_EVENT_ALL || (ev & SPU_EVENT_PITCHLFO)) {
        if (_spu_RQmask & SPU_EVENT_PITCHLFO) {
            _spu_RQmask &= ~SPU_EVENT_PITCHLFO;
            _spu_RXX[(_spu_core << 9) + 0xc0] = _spu_RQ[-16];
            _spu_RXX[(_spu_core << 9) + 0xc1] = _spu_RQ[-15];
            done |= SPU_EVENT_PITCHLFO;
        }
    }
    if (all == SPU_EVENT_ALL || (ev & SPU_EVENT_NOISE)) {
        if (_spu_RQmask & SPU_EVENT_NOISE) {
            _spu_RQmask &= ~SPU_EVENT_NOISE;
            _spu_RXX[(_spu_core << 9) + 0xc2] = _spu_RQ[-14];
            _spu_RXX[(_spu_core << 9) + 0xc3] = _spu_RQ[-13];
            done |= SPU_EVENT_NOISE;
        }
    }
    if (all == SPU_EVENT_ALL || (ev & SPU_EVENT_REVERB)) {
        if (_spu_RQmask & SPU_EVENT_REVERB) {
            _spu_RQmask &= ~SPU_EVENT_REVERB;
            _spu_RXX[(_spu_core << 9) + 0xc6] = _spu_RQ[-10];
            _spu_RXX[(_spu_core << 9) + 0xca] = _spu_RQ[-6];
            _spu_RXX[(_spu_core << 9) + 0xc7] = _spu_RQ[-9];
            _spu_RXX[(_spu_core << 9) + 0xcb] = _spu_RQ[-5];
            done |= SPU_EVENT_REVERB;
        }
    }
    if (all == SPU_EVENT_ALL || (ev & SPU_EVENT_KEY)) {
        if (_spu_RQmask & SPU_EVENT_KEY) {
            _spu_RQmask &= ~SPU_EVENT_KEY;
            _spu_RXX[(_spu_core << 9) + 0xd0] = _spu_RQ[0];
            _spu_RXX[(_spu_core << 9) + 0xd1] = _spu_RQ[1];
            _spu_RXX[(_spu_core << 9) + 0xd2] = _spu_RQ[2];
            _spu_RXX[(_spu_core << 9) + 0xd3] = _spu_RQ[3];
            for (i = 0; i < 4; i++) {
                _spu_RQ[i] = 0;
            }
            done |= SPU_EVENT_KEY;
            if (_spu_env & SPU_ENV_EVENT_QUEUEING) {
                _spu_keystat[_spu_core] = _spu_RQvoice;
            }
        }
    }

    return done;
}
