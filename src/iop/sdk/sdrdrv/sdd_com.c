#include "iop/intrman.h"
#include "iop/libsd.h"
#include "iop/sif.h"
#include "iop/stdio.h"
#include "iop/thbase.h"
#include "sdr_i.h"
#include "sdrcmd.h"

int gRpcArg[16];
extern int bid;
extern volatile int gStThid;

static void *sdrFunc(unsigned int command, void *data, int size);

int sce_sdr_loop(void)
{
    sceSifQueueData qd;
    sceSifServeData sd;

    CpuEnableIntr();
    EnableIntr(INUM_DMA_4);
    EnableIntr(INUM_DMA_7);
    EnableIntr(INUM_SPU);

    if (!sceSifCheckInit())
        sceSifInit();
    sceSifInitRpc(0);

    sceSifSetRpcQueue(&qd, GetThreadId());
    sceSifRegisterRpc(&sd, sce_SDR_DEV, sdrFunc, (void *)gRpcArg, NULL, NULL, &qd);
    sceSifRpcLoop(&qd);

    return 0;
}

int ret = 0;
sceSdEffectAttr gSdrEffectAttr;

static void *sdrFunc(unsigned int command, void *data, int size)
{
    struct ThreadParam param;

    switch (command & 0xfff0) {
    case rSdInit:
        ret = sceSdInit(*((int *)data + 1));
        break;
    case rSdSetParam:
        sceSdSetParam(*((int *)data + 1), *((int *)data + 2));
        break;
    case rSdSetSwitch:
        sceSdSetSwitch(*((int *)data + 1), *((int *)data + 2));
        break;
    case rSdSetAddr:
        sceSdSetAddr(*((int *)data + 1), *((int *)data + 2));
        break;
    case rSdSetCoreAttr:
        sceSdSetCoreAttr(*((int *)data + 1), *((int *)data + 2));
        break;
    case rSdGetParam:
        ret = sceSdGetParam(*((int *)data + 1));
        break;
    case rSdGetSwitch:
        ret = sceSdGetSwitch(*((int *)data + 1));
        break;
    case rSdGetAddr:
        ret = sceSdGetAddr(*((int *)data + 1));
        break;
    case rSdGetCoreAttr:
        ret = sceSdGetCoreAttr(*((int *)data + 1));
        break;
    case rSdNote2Pitch:
        ret = sceSdNote2Pitch(*((int *)data + 1), *((int *)data + 2),
                              *((int *)data + 3), *((int *)data + 4));
        break;
    case rSdPitch2Note:
        ret = sceSdPitch2Note(*((int *)data + 1), *((int *)data + 2),
                              *((int *)data + 3));
        break;
    case rSdProcBatch:
        ret = sceSdProcBatch((sceSdBatch *)*((int *)data + 1),
                             (u_int *)*((int *)data + 2),
                             *((int *)data + 3));
        break;
    case rSdProcBatchEx:
        ret = sceSdProcBatchEx((sceSdBatch *)*((int *)data + 1),
                               (u_int *)*((int *)data + 2),
                               *((int *)data + 3), *((int *)data + 4));
        break;
    case rSdVoiceTrans:
        ret = sceSdVoiceTrans(*((int *)data + 1), *((int *)data + 2),
                              (u_char *)*((int *)data + 3),
                              (u_int)*((int *)data + 4),
                              *((int *)data + 5));
        break;
    case rSdBlockTrans:
        ret = sceSdBlockTrans(*((int *)data + 1), *((int *)data + 2),
                              (u_char *)*((int *)data + 3),
                              *((int *)data + 4));
        break;
    case rSdVoiceTransStatus:
        ret = sceSdVoiceTransStatus(*((int *)data + 1), *((int *)data + 2));
        break;
    case rSdBlockTransStatus:
        ret = sceSdBlockTransStatus(*((int *)data + 1), *((int *)data + 2));
        break;
    case rSdSetTransCallback:
        if (*((int *)data + 1) == 0) {
            ret = (int)sceSdSetTransCallback(0, (sceSdTransCallback)_sce_sdrDMA0CallBackProc);
        } else {
            ret = (int)sceSdSetTransCallback(1, (sceSdTransCallback)_sce_sdrDMA1CallBackProc);
        }
        break;
    case rSdSetIRQCallback:
        ret = (int)sceSdSetIRQCallback((sceSdIRQCallback)_sce_sdrIRQCallBackProc);
        break;
    case rSdSetEffectAttr:
        ret = sceSdSetEffectAttr(command & 0xf, (sceSdEffectAttr *)((int *)data));
        break;
    case rSdGetEffectAttr:
        sceSdGetEffectAttr(command & 0xf, (sceSdEffectAttr *)&ret);
        break;
    case rSdClearEffectWorkArea:
        ret = sceSdClearEffectWorkArea(*((int *)data + 1), *((int *)data + 2),
                                       *((int *)data + 3));
        break;
    case 0xe620:
        param.attr = TH_C;
        param.entry = (void (*)(void *))sce_sdrcb_loop;
        param.initPriority = 34;
        param.stackSize = 0x800;
        param.option = 0;
        gStThid = CreateThread(&param);
        StartThread(gStThid, 0);
        printf("SDR callback thread created\n");
        break;
    default:
        printf("SDR driver error: unknown command %d \n", *((int *)data));
        break;
    }

    return (void *)(&ret);
}
