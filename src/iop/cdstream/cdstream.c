#include "iop/kernel.h"
#include "iop/sif.h"
#include "iop/sifrpc.h"
#include "iop/libsd.h"
#include "iop/libcdvd.h"
#include "iop/string.h"

#define CD_STREAM_SERVER          0x32303030
#define CD_STREAM_CALLBACK_SERVER 0x30303032

#define CD_STREAM_RESET             0x1000
#define CD_STREAM_SET_OUTPUT_VOLUME 0x1004
#define CD_STREAM_SET_VOLUME        0x1005
#define CD_STREAM_SET_BUFFER_SIZE   0x1006
#define CD_STREAM_OPEN              0x1009
#define CD_STREAM_PLAY              0x1010
#define CD_STREAM_STOP              0x1011
#define CD_STREAM_PAUSE             0x1012
#define CD_STREAM_START_CALLBACKS   0x2000

int g_rpcReturn = 0;
int g_cbData = 1;
int g_cbPending = 0;
int g_sectorOffset = 0;
int g_bufferSize = 0;
int g_halfBufferSectors = 0;
int g_cdReading = 0;
int g_playing = 0;
int g_halfToggle = 0;
sceSifClientData g_cbClient = { { 0 } };
extern sceCdRMode g_cdReadMode;
extern sceCdlFILE g_cdFile;
extern int g_cbThreadId;
extern int g_readThreadId;
extern unsigned char *g_streamBuffer;

static int g_rpcBuffer[128];
static int g_startLsn;
static int g_totalSectors;

static int cdStreamMainThread(void);
static int cdStreamRpcThread(void);
static void *cdStreamRpcDispatch(unsigned int command, void *data, int size);
static int cdStreamCallbackThread(void);
int cdStreamNotifyCallback(void);
static int cdStreamReadThread(void);
static void cdStreamSdTransCallback(void);
static void cdStreamCdCallback(int reason);

int start(int argc, char *argv[])
{
    struct BootMode *bootmode;
    struct ThreadParam param;
    int th;

    FlushDcache();
    bootmode = QueryBootMode(3);
    if (bootmode != NULL && (bootmode->flags & 2) != 0)
        return NO_RESIDENT_END;

    CpuEnableIntr();
    if (!sceSifCheckInit())
        sceSifInit();
    sceSifInitRpc(0);

    param.attr = TH_C;
    param.entry = cdStreamMainThread;
    param.initPriority = 34;
    param.stackSize = 0x800;
    param.option = 0;
    th = CreateThread(&param);
    if (th > 0) {
        StartThread(th, 0);
        return RESIDENT_END;
    } else {
        return NO_RESIDENT_END;
    }
}

static int cdStreamMainThread(void)
{
    struct ThreadParam param;
    int th;

    param.attr = TH_C;
    param.entry = cdStreamRpcThread;
    param.initPriority = 35;
    param.stackSize = 0x800;
    param.option = 0;
    th = CreateThread(&param);
    StartThread(th, 0);

    param.attr = TH_C;
    param.entry = cdStreamReadThread;
    param.initPriority = 35;
    param.stackSize = 0x800;
    param.option = 0;
    g_readThreadId = CreateThread(&param);
    StartThread(g_readThreadId, 0);

    SleepThread();
    return 0;
}

static int cdStreamRpcThread(void)
{
    sceSifQueueData qd;
    sceSifServeData sd;

    CpuEnableIntr();
    EnableIntr(INUM_DMA_4);
    EnableIntr(INUM_DMA_7);
    EnableIntr(INUM_SPU);

    sceSifSetRpcQueue(&qd, GetThreadId());
    sceSifRegisterRpc(&sd, CD_STREAM_SERVER, cdStreamRpcDispatch, g_rpcBuffer,
                      NULL, NULL, &qd);
    sceSifRpcLoop(&qd);
    return 0;
}

static void *cdStreamRpcDispatch(unsigned int command, void *data, int size)
{
    struct ThreadParam param;

    switch (command) {
    case CD_STREAM_RESET:
        sceSdInit(0);
        CpuEnableIntr();
        EnableIntr(INUM_DMA_4);
        EnableIntr(INUM_DMA_7);
        EnableIntr(INUM_SPU);
        sceSdSetTransCallback(0, (sceSdTransCallback)cdStreamSdTransCallback);
        sceCdInit(SCECdINIT);
        sceCdCallback(cdStreamCdCallback);
        sceCdDiskReady(0);
        g_cdReadMode.trycount = 0;
        g_cdReadMode.spindlctrl = SCECdSpinNom;
        g_cdReadMode.datapattern = SCECdSecS2048;
        break;

    case CD_STREAM_SET_OUTPUT_VOLUME:
        sceSdSetParam(SD_P_MVOLL | *((int *)data + 1), *((int *)data + 2));
        sceSdSetParam(SD_P_MVOLR | *((int *)data + 1), *((int *)data + 3));
        break;

    case CD_STREAM_SET_VOLUME:
        sceSdSetParam(SD_P_BVOLL | *((int *)data + 1), *((int *)data + 2));
        sceSdSetParam(SD_P_BVOLR | *((int *)data + 1), *((int *)data + 3));
        break;

    case CD_STREAM_SET_BUFFER_SIZE:
        g_streamBuffer = AllocSysMemory(0, *((int *)data + 1), NULL);
        if (g_streamBuffer == NULL) {
            g_rpcReturn = -1;
            return &g_rpcReturn;
        } else {
            g_rpcReturn = (int)g_streamBuffer;
        }
        g_bufferSize = *((int *)data + 1);
        memset(g_streamBuffer, 0, g_bufferSize);
        sceSdBlockTrans(0, SD_TRANS_MODE_WRITE | SD_BLOCK_MEM_DRY | SD_BLOCK_LOOP,
                        g_streamBuffer, g_bufferSize);
        g_rpcReturn = (int)g_streamBuffer;
        break;

    case CD_STREAM_OPEN:
        g_totalSectors = *((int *)data + 1) / 2048;
        g_startLsn = *((int *)data + 2);
        g_halfBufferSectors = g_bufferSize / 4096;
        return NULL;

    case CD_STREAM_PLAY:
        g_playing = 1;
        break;

    case CD_STREAM_PAUSE:
        g_playing = 0;
        break;

    case CD_STREAM_STOP:
        g_playing = 0;
        g_sectorOffset = 0;
        break;

    case CD_STREAM_START_CALLBACKS:
        param.attr = TH_C;
        param.entry = cdStreamCallbackThread;
        param.initPriority = 35;
        param.stackSize = 0x800;
        param.option = 0;
        g_cbThreadId = CreateThread(&param);
        StartThread(g_cbThreadId, 0);
        break;

    default:
        break;
    }
    return &g_rpcReturn;
}

static int cdStreamCallbackThread(void)
{
    int i;

    while (1) {
        if (sceSifBindRpc(&g_cbClient, CD_STREAM_CALLBACK_SERVER, 0) < 0) {
            while (1)
                ;
        }
        i = 10000;
        while (i--)
            ;
        if (g_cbClient.serve != 0)
            break;
    }

    while (1) {
        SleepThread();
        if (g_cbPending != 0) {
            sceSifCallRpc(&g_cbClient, 0, 0, &g_cbData, 64, NULL, 0, NULL, 0);
            g_cbPending = 0;
        }
    }
    return 0;
}

int cdStreamNotifyCallback(void)
{
    g_cbPending = 1;
    iWakeupThread(g_cbThreadId);
    return 1;
}

static int cdStreamReadThread(void)
{
    int lsn;
    int sectors;
    unsigned char *buf;

    while (1) {
        SleepThread();
        if (g_cdReading == 0 && g_playing == 1) {
            buf = g_streamBuffer;
            if (g_halfToggle & 1)
                buf += g_bufferSize / 2;
            if (g_totalSectors <= g_sectorOffset) {
                memset(buf, 0, g_bufferSize);
                lsn = g_startLsn + g_sectorOffset;
                sectors = g_halfBufferSectors - (g_sectorOffset - g_totalSectors);
                g_sectorOffset = 0;
                g_cdReading = 0;
            } else {
                lsn = g_startLsn + g_sectorOffset;
                sectors = g_halfBufferSectors;
                g_sectorOffset += g_halfBufferSectors;
                sceCdRead(lsn, sectors, buf, &g_cdReadMode);
                g_cdReading = 1;
            }
        } else {
            memset(g_streamBuffer, 0, g_bufferSize);
        }
        g_halfToggle++;
    }
    return 0;
}

static void cdStreamSdTransCallback(void)
{
    iWakeupThread(g_readThreadId);
}

static void cdStreamCdCallback(int reason)
{
    switch (reason) {
    case SCECdFuncRead:
        g_cdReading = 0;
        break;
    case SCECdFuncSeek:
        break;
    case SCECdFuncStandby:
        break;
    case SCECdFuncStop:
        break;
    case SCECdFuncPause:
        break;
    default:
        break;
    }
}

sceCdRMode g_cdReadMode = { 0 };
sceCdlFILE g_cdFile = { 0 };
int g_cbThreadId = 0;
int g_readThreadId = 0;
unsigned char *g_streamBuffer = 0;
