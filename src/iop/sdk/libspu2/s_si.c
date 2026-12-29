#include "libspu2_internal.h"

long SpuSetIRQ(long on_off)
{
    int oldstat;
    unsigned long cnt;
    unsigned short tmp;

    if (on_off == SPU_OFF || on_off == SPU_RESET) {
        tmp = _spu_RXX[(_spu_core << 9) + 0xcd];
        _spu_RXX[(_spu_core << 9) + 0xcd] = tmp & ~0x40;
        cnt = 0;
        while (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x40) {
            if (++cnt > 0xf00) {
                printf("SPU:T/O [%s]\n", "wait (IRQ/ON)");
                return SPU_ERROR;
            }
        }
        DisableIntr(INUM_SPU, &oldstat);
    }

    if (on_off == SPU_ON || on_off == SPU_RESET) {
        tmp = _spu_RXX[(_spu_core << 9) + 0xcd];
        _spu_RXX[(_spu_core << 9) + 0xcd] = tmp | 0x40;
        cnt = 0;
        while (!(_spu_RXX[(_spu_core << 9) + 0xcd] & 0x40)) {
            if (++cnt > 0xf00) {
                printf("SPU:T/O [%s]\n", "wait (IRQ/OFF)");
                return SPU_ERROR;
            }
        }
        EnableIntr(INUM_SPU);
    }

    return on_off;
}
