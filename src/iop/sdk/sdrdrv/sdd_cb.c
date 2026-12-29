#include "iop/sif.h"
#include "iop/stdio.h"
#include "iop/thbase.h"
#include "sdr_i.h"

#define SDR_CB_DMA0 1
#define SDR_CB_DMA1 2
#define SDR_CB_IRQ  3

volatile static SdrEECBData eeCBData;
int bid;
volatile int gStThid;
sceSifClientData sdrCbClient;

void sceSifCmdLoop2(void)
{
    while (1) {
        if (eeCBData.mode != 0) {
            sceSifCallRpc(&sdrCbClient, 0, 0, (void *)&eeCBData, sizeof(SdrEECBData),
                          NULL, 0, NULL, 0);
            eeCBData.mode = 0;
        }
        SleepThread();
    }
    return;
}

int _sce_sdrDMA0CallBackProc(void *common)
{
    eeCBData.mode = SDR_CB_DMA0;
    iWakeupThread(gStThid);
    return 1;
}

int _sce_sdrDMA1CallBackProc(void *common)
{
    eeCBData.mode = SDR_CB_DMA1;
    iWakeupThread(gStThid);
    return 1;
}

int _sce_sdrIRQCallBackProc(void *common)
{
    eeCBData.mode = SDR_CB_IRQ;
    iWakeupThread(gStThid);
    return 1;
}

int sce_sdrcb_loop(void)
{
    int i;
    eeCBData.mode = 0;

    while (1) {
        if (sceSifBindRpc(&sdrCbClient, sce_SDRST_CB, 0) < 0) {
            printf("error \n");
            while (1)
                ;
        }
        i = 10000;
        while (i--) {
        }
        if (sdrCbClient.serve != 0)
            break;
    }
    sceSifCmdLoop2();

    return 0;
}
