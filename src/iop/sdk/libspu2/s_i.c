#include "iop/libspu2.h"

extern volatile unsigned short *_spu_RXX;
extern volatile unsigned long _spu_core;
extern void _spu2_config_initialize(void);
extern void _SpuInit(long hot);
extern void _spu2_config_initialize_typically(void);

unsigned long _spu_eea[2] = { 0x0f, 0x0f };

void SpuInit(void)
{
    _spu_core = 0;
    _spu2_config_initialize();
    _SpuInit(0);
    _spu2_config_initialize_typically();
}

unsigned long SpuSetCore(unsigned long core)
{
    unsigned long prev = _spu_core;
    _spu_core = core & 1;
    return prev;
}

unsigned long SpuGetCore(void)
{
    return _spu_core;
}

void SpuSetReverbEndAddr(unsigned long eea)
{
    _spu_eea[_spu_core] = (eea >> 17) & 0xf;
    _spu_RXX[(_spu_core << 9) + 0x19e] = _spu_eea[_spu_core];
}

unsigned long SpuGetReverbEndAddr(void)
{
    return (_spu_RXX[(_spu_core << 9) + 0x19e] << 17) | 0x1ffff;
}
