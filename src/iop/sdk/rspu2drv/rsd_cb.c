#include "iop/kernel.h"
#include "iop/sif.h"
#include "iop/libspu2.h"
#include "iop/rspu2cmd.h"
#include "rs_i.h"

SpuStEnv *gStPtr;
SpuStEnv gStBuff;

volatile static SpuEECBData eeCBData;
volatile int gStThid;
int bid;
sceSifClientData cd;

void sceSifCmdLoop2(void)
{
    while (1) {
        if (eeCBData.mode != 0) {
            sceSifCallRpc(&cd, 0, 0, (void *)&eeCBData, sizeof(SpuEECBData), NULL, 0, NULL, 0);

            if (eeCBData.mode <= SPU_CB_ST_FINISH) {
                memcpy((unsigned char *)gStPtr, (unsigned char *)&gStBuff, sizeof(SpuStEnv));
            }
            eeCBData.mode = 0;
        }
        SleepThread();
    }
    return;
}

int DMA0CallBackProc(void *common)
{
    eeCBData.mode = SPU_CB_DMA0;
    iWakeupThread(gStThid);
    return 1;
}

int DMA1CallBackProc(void *common)
{
    eeCBData.mode = SPU_CB_DMA1;
    iWakeupThread(gStThid);
    return 1;
}

int IRQCallBackProc(void *common)
{
    eeCBData.mode = SPU_CB_IRQ;
    iWakeupThread(gStThid);
    return 1;
}

SpuStCallbackProc spustCB_preparation_finished(unsigned long voice_bit, long p_status)
{
    eeCBData.mode = SPU_CB_ST_PREPARE;
    eeCBData.voice_bit = voice_bit;
    eeCBData.status = p_status;

    iWakeupThread(gStThid);
    return 0;
}

SpuStCallbackProc spustCB_transfer_finished(unsigned long voice_bit, long t_status)
{
    eeCBData.mode = SPU_CB_ST_TRANS;
    eeCBData.voice_bit = voice_bit;
    eeCBData.status = t_status;

    iWakeupThread(gStThid);
    return 0;
}

SpuStCallbackProc spustCB_stream_finished(unsigned long voice_bit, long s_status)
{
    eeCBData.mode = SPU_CB_ST_FINISH;
    eeCBData.voice_bit = voice_bit;
    eeCBData.status = s_status;

    iWakeupThread(gStThid);
    return 0;
}

int sce_spust_loop(void)
{
    int i;
    eeCBData.mode = 0;

    while (1) {
        if (sceSifBindRpc(&cd, sce_SPUST_CB, 0) < 0) {
            printf("error \n");
            while (1) {
            }
        }
        i = 10000;
        while (i--) {
        }
        if (cd.serve != 0)
            break;
    }
    sceSifCmdLoop2();

    return 0;
}
