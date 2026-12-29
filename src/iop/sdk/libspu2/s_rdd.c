#include "iop/libspu2.h"

extern volatile unsigned short *_spu_RXX;
extern unsigned long _spu_core;
extern void _spu_Fr_(unsigned char *addr, unsigned long offset, unsigned long size);

long SpuReadDecodedData(SpuDecodedData *d_data, long flag)
{
    unsigned long offset;
    unsigned long size;

    switch (flag) {
    case SPU_CDONLY:
        offset = 0;
        size = 32;
        break;
    case SPU_VOICEONLY:
        d_data = (SpuDecodedData *)((unsigned char *)d_data + 2048);
        offset = 256;
        size = 32;
        break;
    default:
        offset = 0;
        size = 64;
        break;
    }

    _spu_Fr_((unsigned char *)d_data, offset, size);

    if (_spu_RXX[(_spu_core << 9) + 0x1a2] & 0x800) {
        return SPU_DECODED_SECONDHALF;
    } else {
        return SPU_DECODED_FIRSTHALF;
    }
}
