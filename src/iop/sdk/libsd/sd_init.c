#include "iop/intrman.h"
#include "sd_internal.h"

sceSdEffectAttr g_sd_effect_attr[2] = { { 0 }, { 0 } };
int g_sd_init_flag = 0;
sceSdIRQCallback g_sd_spu2_intr = NULL;
int g_sd_trans_intr_mode[2] = { 0, 1 };

int g_sd_core;
volatile u_short g_sd_dma_finish[2];
u_int g_sd_rev_addr[2];
volatile sceSdTransCallback g_sd_trans_cb[2];

void _sd_init_soft(int flag)
{
    int i;

    if ((flag & 0xf) == 0)
        _sd_reset(0);

    g_sd_trans_status[0] = 1;
    g_sd_trans_status[1] = 1;
    g_sd_trans_cb[0] = NULL;
    g_sd_trans_cb[1] = NULL;
    g_sd_irq_cb = NULL;

    _sd_init_intr();

    for (i = 0; i < 2; i++) {
        g_sd_effect_attr[i].mode = 0;
        g_sd_effect_attr[i].depth_L = 0;
        g_sd_effect_attr[i].depth_R = 0;
        g_sd_effect_attr[i].delay = 0;
        g_sd_effect_attr[i].feedback = 0;
    }

    if ((flag & 0xf) == 0) {
        for (i = 0; i < 2; i++) {
            u_int eea = _sd_get_eea(i);
            u_int span = (g_sd_rev_workareasize[0] << 3) - 2;
            g_sd_rev_addr[i] = eea - span;
            g_sd_core = i;
            _sd_set_addr(0x170, g_sd_rev_addr[i], 1);
        }
    }

    g_sd_trans_mode[0] = 0;
    g_sd_trans_mode[1] = 0;
}

static int _sd_spu2_intr_handler(void *arg)
{
    return g_sd_spu2_intr(arg);
}

void _sd_init_intr(void)
{
    g_sd_init_flag = 1;
    CpuDisableIntr();
    ReleaseIntrHandler(INUM_DMA_4);
    ReleaseIntrHandler(INUM_DMA_7);
    RegisterIntrHandler(INUM_DMA_4, HTYPE_C, _sd_dma_intr_handler,
                        &g_sd_trans_intr_mode[0]);
    RegisterIntrHandler(INUM_DMA_7, HTYPE_C, _sd_dma_intr_handler,
                        &g_sd_trans_intr_mode[1]);
    g_sd_dma_finish[0] = 0;
    g_sd_dma_finish[1] = 0;
    CpuEnableIntr();
    ReleaseIntrHandler(INUM_SPU);
    RegisterIntrHandler(INUM_SPU, HTYPE_C, _sd_spu2_intr_handler, NULL);
}

int sceSdInit(int flag)
{
    _sd_init_hw();
    _sd_init_soft(flag);
    _sd_init_voices();
    _sd_init_core(flag & 0xf);
    return 0;
}

int sceSdQuit(void)
{
    int res;

    _sd_block_stop(0);
    _sd_block_stop(1);

    DisableIntr(INUM_DMA_7, &res);
    DisableIntr(INUM_DMA_4, &res);
    DisableIntr(INUM_SPU, &res);
    ReleaseIntrHandler(INUM_DMA_7);
    ReleaseIntrHandler(INUM_DMA_4);
    ReleaseIntrHandler(INUM_SPU);

    return 0;
}
