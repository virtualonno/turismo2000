#include "libspu2_internal.h"

static char __ps2_libinfo__[] __attribute__((unused)) = "PsIIlibspu2 14";

long _spu_EVdma = 0;
unsigned long _spu_keystat[SPU2_CORE_MAX] = { 0, 0 };
long _spu_trans_mode = 0;
long _spu_rev_flag = 0;
long _spu_rev_reserve_wa = 0;
unsigned long _spu_rev_offsetaddr = 0;
SpuReverbAttr _spu_rev_attr = { 0, 0, { 0, 0 }, 0, 0 };
unsigned long _spu_RQvoice = 0;
unsigned long _spu_RQmask = 0;
unsigned short _spu_voice_centerNote[2][24] = {
    {
        0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
        0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
        0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
    },
    {
        0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
        0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
        0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
    },
};
unsigned long _spu_env = 0;
long _spu_isCalled = 0;
SpuIRQCallbackProc _spu_irq_callback = NULL;

void _SpuInit(long hot)
{
    int i, j;

    _spu_init(hot);
    if (!hot) {
        for (j = 0; j < 24; j++) {
            for (i = 23; i >= 0; i--) {
                _spu_voice_centerNote[_spu_core][i] = 0xc000;
            }
        }
    }

    SpuStart();

    if (!hot) {
        unsigned long end_addr;
        unsigned long wa_size;

        _spu_rev_flag = 0;
        _spu_rev_reserve_wa = 0;
        _spu_rev_attr.mode = 0;
        _spu_rev_attr.depth.left = 0;
        _spu_rev_attr.depth.right = 0;
        _spu_rev_attr.delay = 0;
        _spu_rev_attr.feedback = 0;
        end_addr = SpuGetReverbEndAddr();
        wa_size = (_spu_rev_workareasize[0] << 3) - 2;
        _spu_rev_offsetaddr = end_addr - wa_size;
        _spu_FsetRXX(0x170, _spu_rev_offsetaddr, 1);
    }

    _spu_keystat[0] = 0;
    _spu_keystat[1] = 0;
    _spu_AllocBlockNum = 0;
    _spu_AllocLastNum = 0;
    _spu_memList = NULL;
    _spu_trans_mode = 0;
    _spu_transMode = 0;
    _spu_RQmask = 0;
    _spu_RQvoice = 0;
    _spu_env = 0;
}

long _SpuDefaultCallback(void *arg)
{
    return ((long (*)(void))_spu_irq_callback)();
}

void SpuStart(void)
{
    int dummy = 0;

    _spu_isCalled = 1;
    CpuDisableIntr();
    _SpuDataCallback(_spu_FiDMA);
    _SpuAutoDMACallback(_spu_FiAutoDMA);
    gDMADeliverEvent = 0;
    CpuEnableIntr();
    EnableIntr(INUM_DMA_4);
    EnableIntr(INUM_DMA_7);
    ReleaseIntrHandler(INUM_SPU);
    RegisterIntrHandler(INUM_SPU, HTYPE_C, (intr_handler)_SpuDefaultCallback, &dummy);
}
