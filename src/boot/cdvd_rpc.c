#include "sif_internal.h"
#include "ee_kernel_calls.h"
#include <libcdvd.h>
#include <sifcmd.h>
#include <libpad.h>
#include "c_library.h"
#include "mpeg_decode.h"
#include "pad_internal.h"

/* The second half of libpad, libcdvd and the first routine of libmpeg. */

/* The services of cdvdman.irx and their commands. */
enum {
    CDVD_SERVICE_INIT = 0x80000592,
    CDVD_SERVICE_S_COMMAND = 0x80000593,
    CDVD_SERVICE_N_COMMAND = 0x80000595,
    CDVD_SERVICE_SEARCH_FILE = 0x80000597,
    CDVD_SERVICE_DISK_READY = 0x8000059a
};

/* Commands that move the drive. Only one runs at a time. */
enum {
    CDVD_N_READ = 1,
    CDVD_N_GET_TOC = 4,
    CDVD_N_SEEK,
    CDVD_N_STANDBY,
    CDVD_N_STOP,
    CDVD_N_PAUSE,
    CDVD_N_STREAM,
    CDVD_N_READ_IOP_MEMORY = 13,
    CDVD_N_DISK_READY
};

/* Commands that ask for a state. */
enum {
    CDVD_S_READ_CLOCK = 1,
    CDVD_S_GET_DISK_TYPE = 3,
    CDVD_S_GET_ERROR,
    CDVD_S_TRAY_REQUEST,
    CDVD_S_STATUS = 12,
    CDVD_S_BREAK = 22
};

/* What the callback of sceCdCallback gets. */
enum {
    CDVD_FUNCTION_EXIT = -1,            /* only for the thread itself: it ends */
    CDVD_FUNCTION_NONE = 0,
    CDVD_FUNCTION_READ,
    CDVD_FUNCTION_GET_TOC = 3,
    CDVD_FUNCTION_SEEK,
    CDVD_FUNCTION_STANDBY,
    CDVD_FUNCTION_STOP,
    CDVD_FUNCTION_PAUSE
};

enum {
    CDVD_STREAM_START = 1,
    CDVD_STREAM_READ,
    CDVD_STREAM_STOP,
    CDVD_STREAM_SEEK,
    CDVD_STREAM_INIT,
    CDVD_STREAM_STATUS
};

enum { CDVD_DISK_NOT_READY = 6 };

struct CdSearchFileRequest {
    sceCdlFILE file;                    /* the IOP writes it */
    char name[256];
    sceCdlFILE *dest;
};

struct CdStreamRequest {
    int sector, count;
    unsigned char *data;
    int command;
    sceCdRMode mode;
};

/* The IOP can only send whole 64-byte lines. The rest of a read comes here. */
struct CdReadEdges {
    int first, last;
    unsigned char *start, *end;
    unsigned char head[64], tail[64];
};

/* What the IOP needs to read sectors. It gets addresses as plain words. */
struct CdReadRequest {
    unsigned int sector, count;
    unsigned int data;
    sceCdRMode mode;
    unsigned int edges, position;
};

/* libcdvd is built without small data. The sections and the open bounds below keep its variables
   out of the range of $gp. */
extern int gCdvdDebugLevel __attribute__((section(".data")));
extern int gCdvdCallbackThreadId __attribute__((section(".data")));
extern volatile int gCdvdNCmdSema __attribute__((section(".data")));
extern volatile int gCdvdSCmdSema __attribute__((section(".data")));
extern volatile int gCdvdCallbackSema __attribute__((section(".data")));
extern volatile int gCdvdCallbackPending __attribute__((section(".data")));
extern int gCdvdSearchFileBindStatus __attribute__((section(".data")));
extern int gCdvdNCmdBindStatus __attribute__((section(".data")));
extern int gCdvdUnusedBindStatus1 __attribute__((section(".data")));
extern int gCdvdSCmdBindStatus __attribute__((section(".data")));
extern int gCdvdDiskReadyBindStatus __attribute__((section(".data")));
extern int gCdvdUnusedBindStatus2 __attribute__((section(".data")));
extern int gCdvdInitBindStatus __attribute__((section(".data")));
extern void (*gCdvdCallback)(int) __attribute__((section(".data")));
extern volatile int gCdvdActiveCommand __attribute__((section(".data")));
extern volatile int gCdvdCallbackCommand __attribute__((section(".data")));
extern sceCdRMode gCdvdDefaultStreamMode[];

extern int gCdvdCallerThreadId __attribute__((section(".bss")));
extern struct ThreadParam gCdvdCallerThreadStatus, gCdvdCallbackThreadParams;

extern sceSifClientData gCdvdSearchFileRpcClient;
extern struct CdSearchFileRequest gCdvdSearchFileRequest;
extern int gCdvdSearchFileResult __attribute__((section(".bss")));

extern sceSifClientData gCdvdNCmdRpcClient;
extern int gCdvdNCmdRpcReply[];
extern struct CdReadRequest gCdReadRpcArgs;
extern unsigned int gCdReadPosition __attribute__((section(".bss")));
extern struct CdReadEdges gCdReadCallbackBuffer;
extern unsigned int gCdGetTocRpcArgs[3];
extern unsigned char gCdTocBuffer[2064];
extern unsigned int gCdSeekLbn __attribute__((section(".bss")));
extern struct CdStreamRequest gCdStreamRequest;

extern sceSifClientData gCdSCmdRpcClient;
extern int gCdSCmdRpcReply[];
extern int gCdTrayReqRpcArgs[];

extern sceSifClientData gCdDiskReadyRpcClient;
extern int gCdDiskReadyRpcArgs[];

extern sceSifClientData gCdInitRpcClient;
extern int gCdvdInitMode __attribute__((section(".bss")));

int sceCdStStat(void);
int sceCdStream(int sector, int count, unsigned char *data, int command, sceCdRMode *mode);

int scePadInfoAct(int port, int slot, int actuator, int term)
{
    gPadRpcBuffer[0] = PAD_RPC_INFO_ACT;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = actuator;
    gPadRpcBuffer[4] = term;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoAct: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[5];
}

int scePadInfoComb(int port, int slot, int list, int offset)
{
    gPadRpcBuffer[0] = PAD_RPC_INFO_COMB;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = list;
    gPadRpcBuffer[4] = offset;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoComb: rpc error\n");
        return -1;
    }
    return gPadRpcBuffer[5];
}

int scePadInfoMode(int port, int slot, int mode, int offset)
{
    gPadRpcBuffer[0] = PAD_RPC_INFO_MODE;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = mode;
    gPadRpcBuffer[4] = offset;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadInfoMode: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[5];
}

int scePadSetMainMode(int port, int slot, int mode, int lock)
{
    gPadRpcBuffer[0] = PAD_RPC_SET_MAIN_MODE;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = mode;
    gPadRpcBuffer[4] = lock;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetMainMode: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer[5] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer[5];
}

int scePadSetActDirect(int port, int slot, const unsigned char *data)
{
    int *args = gPadRpcBuffer;
    unsigned char *direct;
    int i;

    args[0] = PAD_RPC_SET_ACT_DIRECT;
    args[1] = port;
    args[2] = slot;
    direct = (unsigned char *)&args[3];
    for (i = 0; i < 6; i++)
        direct[i] = data[i];

    if (sceSifCallRpc(&gPadRpcClients[0], 1, 0,
                      args, sizeof(gPadRpcBuffer), args, sizeof(gPadRpcBuffer), 0, 0) < 0) {
        kprintf("PadSetActDirect: rpc error\n");
        return 0;
    }
    return args[5];
}

int scePadSetActAlign(int port, int slot, const unsigned char *data)
{
    int *args = gPadRpcBuffer;
    unsigned char *align;
    int i;

    args[0] = PAD_RPC_SET_ACT_ALIGN;
    args[1] = port;
    args[2] = slot;
    align = (unsigned char *)&args[3];
    for (i = 0; i < 6; i++)
        align[i] = data[i];

    if (sceSifCallRpc(&gPadRpcClients[0], 1, 0,
                      args, sizeof(gPadRpcBuffer), args, sizeof(gPadRpcBuffer), 0, 0) < 0) {
        kprintf("PadSetActAlign: rpc error\n");
        return 0;
    }
    if (args[5] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return args[5];
}

int scePadGetButtonMask(int port, int slot)
{
    gPadRpcBuffer[0] = PAD_RPC_GET_BUTTON_MASK;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadGetButtonMask: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[3];
}

int scePadSetButtonInfo(int port, int slot, int mask)
{
    gPadRpcBuffer[0] = PAD_RPC_SET_BUTTON_INFO;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    gPadRpcBuffer[3] = mask;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer[4] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer[4];
}

/* A controller whose buttons feel the pressure has a bit for each of 18 bytes of data. */
int scePadInfoPressMode(int port, int slot)
{
    return scePadGetButtonMask(port, slot) == 0x3ffff;
}

/* One bit for each of the twelve buttons that can feel it. */
int scePadEnterPressMode(int port, int slot)
{
    return scePadSetButtonInfo(port, slot, 0xfff);
}

int scePadExitPressMode(int port, int slot)
{
    return scePadSetButtonInfo(port, slot, 0);
}

int scePadSetVrefParam(int port, int slot, const unsigned char *data)
{
    gPadRpcBuffer[0] = PAD_RPC_SET_VREF_PARAM;
    gPadRpcBuffer[1] = port;
    gPadRpcBuffer[2] = slot;
    memcpy(&gPadRpcBuffer[3], data, 12);
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    if (gPadRpcBuffer[7] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return gPadRpcBuffer[7];
}

int scePadGetPortMax(void)
{
    gPadRpcBuffer[0] = PAD_RPC_GET_PORT_MAX;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[3];
}

int scePadGetSlotMax(int port)
{
    gPadRpcBuffer[0] = PAD_RPC_GET_SLOT_MAX;
    gPadRpcBuffer[1] = port;
    if (CALL_PAD_SERVICE() < 0) {
        kprintf("PadSetButtonInfo: rpc error\n");
        return 0;
    }
    return gPadRpcBuffer[3];
}

int *sceCdCallback(void (*callback)(int))
{
    void (*previous)(int);

    if (sceCdSync(1))
        return 0;
    previous = gCdvdCallback;
    gCdvdCallback = callback;
    return (int *)previous;
}

void cd_callback(void *arg)
{
    gCdvdActiveCommand = *(int *)arg;
    gCdvdCallbackCommand = gCdvdActiveCommand;
    iSignalSema(gCdvdNCmdSema);
    if (gCdvdCallbackThreadId && gCdvdCallback)
        iSignalSema(gCdvdCallbackSema);
    else
        gCdvdCallbackPending = 0;
    gCdvdActiveCommand = CDVD_FUNCTION_NONE;
}

void _Cdvd_cbLoop(void *arg)
{
    for (;;) {
        WaitSema(gCdvdCallbackSema);
        if (gCdvdActiveCommand == CDVD_FUNCTION_EXIT)
            ExitThread();
        if (gCdvdDebugLevel > 0)
            printf("sceCdCbfunc= %d sceCdCbfunc_num= %d\n", (int)gCdvdCallback,
                   gCdvdCallbackCommand);
        if (gCdvdCallback && gCdvdCallbackCommand)
            gCdvdCallback(gCdvdCallbackCommand);
        gCdvdCallbackPending = 0;
    }
}

int sceCdInitEeCB(int priority, void *stack, int stackSize)
{
    int created = 1;

    if (gCdvdCallbackThreadId == 0) {
        gCdvdCallerThreadId = GetThreadId();
        ReferThreadStatus(gCdvdCallerThreadId, &gCdvdCallerThreadStatus);
        gCdvdCallbackThreadParams.stackSize = stackSize;
        gCdvdCallbackThreadParams.gpReg = g_sifLinkerGp;
        gCdvdCallbackThreadParams.entry = _Cdvd_cbLoop;
        gCdvdCallbackThreadParams.stack = stack;
        gCdvdCallbackThreadParams.initPriority = priority;
        gCdvdCallbackThreadId = CreateThread(&gCdvdCallbackThreadParams);
        StartThread(gCdvdCallbackThreadId, 0);
    } else {
        ChangeThreadPriority(gCdvdCallbackThreadId, priority);
        created = 0;
    }
    return created;
}

void cd_read_intr(void *arg)
{
    struct CdReadEdges *edges = (struct CdReadEdges *)UNCACHED_ALIAS(arg);
    unsigned char *dst;
    int i;

    if (edges->first > 0) {
        dst = edges->start;
        for (i = 0; i < edges->first; i++)
            dst[i] = edges->head[i];
    }
    if (edges->last > 0) {
        dst = edges->end;
        for (i = 0; i < edges->last; i++)
            dst[i] = edges->tail[i];
    }
    cd_callback((int *)&gCdvdActiveCommand);
}

void cmd_sem_init(void)
{
    struct SemaParam sema;

    if (gCdvdNCmdSema == -1 || gCdvdSCmdSema == -1) {
        sema.option = 0;
        sema.initCount = 1;
        sema.maxCount = 1;
        gCdvdNCmdSema = CreateSema(&sema);
        gCdvdSCmdSema = CreateSema(&sema);
        sema.initCount = 0;
        gCdvdCallbackSema = CreateSema(&sema);
        gCdvdCallbackPending = 0;
    }
}

void cdvd_exit(void)
{
    DeleteSema(gCdvdNCmdSema);
    DeleteSema(gCdvdSCmdSema);
    DeleteSema(gCdvdCallbackSema);
    gCdvdActiveCommand = CDVD_FUNCTION_EXIT;
    iWakeupThread(gCdvdCallbackThreadId);
}

sceCdlLOCCD *sceCdIntToPos(int lbn, sceCdlLOCCD *pos)
{
    lbn += 150;
    pos->sector = itob(lbn % 75);
    lbn /= 75;
    pos->second = itob(lbn % 60);
    lbn /= 60;
    pos->minute = itob(lbn);
    return pos;
}

int sceCdPosToInt(sceCdlLOCCD *pos)
{
    return (btoi(pos->minute) * 60 + btoi(pos->second)) * 75 + btoi(pos->sector) - 150;
}

int sceCdSearchFile(sceCdlFILE *file, const char *name)
{
    int i, result, len;
    char *src, *dst;

    cmd_sem_init();
    result = PollSema(gCdvdNCmdSema);
    if (gCdvdNCmdSema != result)
        return 0;
    ReferThreadStatus(gCdvdCallerThreadId, &gCdvdCallerThreadStatus);
    if (sceCdSync(1)) {
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    sceSifInitRpc(0);
    if (gCdvdSearchFileBindStatus < 0) {
        for (;;) {
            if (sceSifBindRpc(&gCdvdSearchFileRpcClient, CDVD_SERVICE_SEARCH_FILE, 0) < 0) {
                if (gCdvdDebugLevel > 0)
                    printf("Libcdvd bind err CdSearchFile\n");
                i = SIF_RPC_RETRY_DELAY;
                while (i--)
                    ;
                continue;
            }
            if (gCdvdSearchFileRpcClient.serve) {
                gCdvdSearchFileBindStatus = 0;
                break;
            }
            i = SIF_RPC_RETRY_DELAY;
            while (i--)
                ;
        }
    }
    for (len = 0; len < 256; len++)
        if (!(gCdvdSearchFileRequest.name[len] = name[len]))
            break;
    if (len == 256)
        gCdvdSearchFileRequest.name[255] = 0;
    gCdvdSearchFileRequest.dest = &gCdvdSearchFileRequest.file;
    if (gCdvdDebugLevel > 0)
        printf("ee call cmd search %s\n", gCdvdSearchFileRequest.name);
    sceSifWriteBackDCache(&gCdvdSearchFileRequest, sizeof(gCdvdSearchFileRequest));
    if (sceSifCallRpc(&gCdvdSearchFileRpcClient, 0, 0,
                      &gCdvdSearchFileRequest, sizeof(gCdvdSearchFileRequest),
                      &gCdvdSearchFileResult, sizeof(int), 0, 0) < 0) {
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    src = (char *)&gCdvdSearchFileRequest.file;
    dst = (char *)file;
    for (i = 0; i < sizeof(*file); i++)
        *dst++ = *src++;
    if (gCdvdDebugLevel > 0)
        printf("search name %s\n", file->name);
    if (gCdvdDebugLevel > 0)
        printf("search size %d\n", file->size);
    if (gCdvdDebugLevel > 0)
        printf("search loc lbn %d\n", file->lsn);
    result = *(int *)UNCACHED_ALIAS(&gCdvdSearchFileResult);
    SignalSema(gCdvdNCmdSema);
    return result;
}

int ncmd_prechk(void)
{
    int i, result;

    cmd_sem_init();
    result = PollSema(gCdvdNCmdSema);
    if (gCdvdNCmdSema != result)
        return 0;
    ReferThreadStatus(gCdvdCallerThreadId, &gCdvdCallerThreadStatus);
    if (sceCdSync(1)) {
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    sceSifInitRpc(0);
    if (gCdvdNCmdBindStatus < 0) {
        for (;;) {
            if (sceSifBindRpc(&gCdvdNCmdRpcClient, CDVD_SERVICE_N_COMMAND, 0) < 0) {
                if (gCdvdDebugLevel > 0)
                    printf("Libcdvd bind err N CMD\n");
                i = SIF_RPC_RETRY_DELAY;
                while (i--)
                    ;
                continue;
            }
            if (gCdvdNCmdRpcClient.serve) {
                gCdvdNCmdBindStatus = 0;
                break;
            }
            i = SIF_RPC_RETRY_DELAY;
            while (i--)
                ;
        }
    }
    return 1;
}

int sceCdNcmdDiskReady(void)
{
    if (!ncmd_prechk())
        return 0;
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_DISK_READY, 0,
                      0, 0, gCdvdNCmdRpcReply, sizeof(int), 0, 0) < 0) {
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    SignalSema(gCdvdNCmdSema);
    return *(int *)UNCACHED_ALIAS(gCdvdNCmdRpcReply);
}

unsigned int sceCdGetReadPos(void)
{
    if (gCdvdActiveCommand == CDVD_FUNCTION_READ)
        return *(unsigned int *)UNCACHED_ALIAS(&gCdReadPosition);
    return 0;
}

int sceCdRead(unsigned int lbn, unsigned int sectors, void *buffer, sceCdRMode *mode)
{
    int size;

    if (sceCdNcmdDiskReady() == CDVD_DISK_NOT_READY)
        return 0;
    if (!ncmd_prechk())
        return 0;
    gCdReadRpcArgs.sector = lbn;
    gCdReadRpcArgs.count = sectors;
    gCdReadRpcArgs.data = (unsigned int)buffer;
    gCdReadRpcArgs.mode.trycount = mode->trycount;
    gCdReadRpcArgs.mode.spindlctrl = mode->spindlctrl;
    gCdReadRpcArgs.mode.datapattern = mode->datapattern;
    gCdReadRpcArgs.edges = (unsigned int)&gCdReadCallbackBuffer;
    gCdReadRpcArgs.position = (unsigned int)&gCdReadPosition;
    switch (mode->datapattern) {
    case SCECdSecS2048:
        size = sectors * 2048;
        break;
    case SCECdSecS2328:
        size = sectors * 2328;
        break;
    case SCECdSecS2340:
        size = sectors * 2340;
        break;
    default:
        size = sectors * 2048;
        break;
    }
    sceSifWriteBackDCache(buffer, size);
    sceSifWriteBackDCache(&gCdReadRpcArgs, sizeof(gCdReadRpcArgs));
    if (gCdvdDebugLevel > 0)
        printf("call cdread cmd\n");
    gCdvdActiveCommand = CDVD_FUNCTION_READ;
    gCdvdCallbackPending = 1;
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_READ, SIF_RPCM_NOWAIT,
                      &gCdReadRpcArgs, sizeof(gCdReadRpcArgs), 0, 0,
                      cd_read_intr, &gCdReadCallbackBuffer) < 0) {
        gCdvdActiveCommand = CDVD_FUNCTION_NONE;
        gCdvdCallbackPending = 0;
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    if (gCdvdDebugLevel > 0)
        printf("cdread end\n");
    SignalSema(gCdvdNCmdSema);
    return 1;
}

int sceCdReadIOPm(unsigned int lbn, unsigned int sectors, void *buffer, sceCdRMode *mode)
{
    if (sceCdNcmdDiskReady() == CDVD_DISK_NOT_READY)
        return 0;
    if (!ncmd_prechk())
        return 0;
    gCdReadRpcArgs.sector = lbn;
    gCdReadRpcArgs.count = sectors;
    gCdReadRpcArgs.data = (unsigned int)buffer;
    gCdReadRpcArgs.mode.trycount = mode->trycount;
    gCdReadRpcArgs.mode.spindlctrl = mode->spindlctrl;
    gCdReadRpcArgs.mode.datapattern = mode->datapattern;
    gCdReadRpcArgs.edges = (unsigned int)&gCdReadCallbackBuffer;
    gCdReadRpcArgs.position = (unsigned int)&gCdReadPosition;
    sceSifWriteBackDCache(&gCdReadRpcArgs, sizeof(gCdReadRpcArgs));
    gCdvdActiveCommand = CDVD_FUNCTION_READ;
    gCdvdCallbackPending = 1;
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_READ_IOP_MEMORY, SIF_RPCM_NOWAIT,
                      &gCdReadRpcArgs, sizeof(gCdReadRpcArgs), 0, 0,
                      cd_read_intr, &gCdReadCallbackBuffer) < 0) {
        gCdvdActiveCommand = CDVD_FUNCTION_NONE;
        gCdvdCallbackPending = 0;
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    if (gCdvdDebugLevel > 0)
        printf("cdread end\n");
    SignalSema(gCdvdNCmdSema);
    return 1;
}

int sceCdGetToc(unsigned char *toc)
{
    int result;

    if (!ncmd_prechk())
        return 0;
    gCdGetTocRpcArgs[0] = (unsigned int)gCdTocBuffer;
    sceSifWriteBackDCache(gCdTocBuffer, sizeof(gCdTocBuffer));
    sceSifWriteBackDCache(gCdGetTocRpcArgs, sizeof(gCdGetTocRpcArgs));
    gCdvdActiveCommand = CDVD_FUNCTION_GET_TOC;
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_GET_TOC, 0,
                      gCdGetTocRpcArgs, sizeof(gCdGetTocRpcArgs),
                      gCdvdNCmdRpcReply, 2 * sizeof(int), 0, 0) < 0) {
        gCdvdActiveCommand = CDVD_FUNCTION_NONE;
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    gCdvdActiveCommand = CDVD_FUNCTION_NONE;
    result = gCdvdNCmdRpcReply[0];
    if (gCdvdNCmdRpcReply[1] == 0)
        memcpy(toc, UNCACHED_ALIAS(gCdTocBuffer), 1024);
    else
        memcpy(toc, UNCACHED_ALIAS(gCdTocBuffer), 2064);
    SignalSema(gCdvdNCmdSema);
    return result;
}

int sceCdSeek(unsigned int lbn)
{
    if (sceCdNcmdDiskReady() == CDVD_DISK_NOT_READY)
        return 0;
    if (!ncmd_prechk())
        return 0;
    gCdSeekLbn = lbn;
    sceSifWriteBackDCache(&gCdSeekLbn, sizeof(gCdSeekLbn));
    gCdvdActiveCommand = CDVD_FUNCTION_SEEK;
    gCdvdCallbackPending = 1;
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_SEEK, SIF_RPCM_NOWAIT,
                      &gCdSeekLbn, sizeof(gCdSeekLbn), 0, 0,
                      cd_callback, (int *)&gCdvdActiveCommand) < 0) {
        gCdvdActiveCommand = CDVD_FUNCTION_NONE;
        gCdvdCallbackPending = 0;
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    SignalSema(gCdvdNCmdSema);
    return 1;
}

int sceCdStandby(void)
{
    if (sceCdNcmdDiskReady() == CDVD_DISK_NOT_READY)
        return 0;
    if (!ncmd_prechk())
        return 0;
    gCdvdActiveCommand = CDVD_FUNCTION_STANDBY;
    gCdvdCallbackPending = 1;
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_STANDBY, SIF_RPCM_NOWAIT, 0, 0, 0, 0,
                      cd_callback, (int *)&gCdvdActiveCommand) < 0) {
        gCdvdActiveCommand = CDVD_FUNCTION_NONE;
        gCdvdCallbackPending = 0;
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    SignalSema(gCdvdNCmdSema);
    return 1;
}

int sceCdStop(void)
{
    if (sceCdNcmdDiskReady() == CDVD_DISK_NOT_READY)
        return 0;
    if (!ncmd_prechk())
        return 0;
    gCdvdActiveCommand = CDVD_FUNCTION_STOP;
    gCdvdCallbackPending = 1;
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_STOP, SIF_RPCM_NOWAIT, 0, 0, 0, 0,
                      cd_callback, (int *)&gCdvdActiveCommand) < 0) {
        gCdvdActiveCommand = CDVD_FUNCTION_NONE;
        gCdvdCallbackPending = 0;
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    SignalSema(gCdvdNCmdSema);
    return 1;
}

int sceCdPause(void)
{
    if (sceCdNcmdDiskReady() == CDVD_DISK_NOT_READY)
        return 0;
    if (!ncmd_prechk())
        return 0;
    gCdvdActiveCommand = CDVD_FUNCTION_PAUSE;
    gCdvdCallbackPending = 1;
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_PAUSE, SIF_RPCM_NOWAIT, 0, 0, 0, 0,
                      cd_callback, (int *)&gCdvdActiveCommand) < 0) {
        gCdvdActiveCommand = CDVD_FUNCTION_NONE;
        gCdvdCallbackPending = 0;
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    SignalSema(gCdvdNCmdSema);
    return 1;
}

int sceCdSync(int mode)
{
    if (mode == 0) {
        if (gCdvdDebugLevel > 0)
            printf("N cmd wait\n");
        while (gCdvdCallbackPending || sceSifCheckStatRpc(&gCdvdNCmdRpcClient.rpcd))
            ;
        return 0;
    }
    if (gCdvdCallbackPending || sceSifCheckStatRpc(&gCdvdNCmdRpcClient.rpcd))
        return 1;
    return 0;
}

int sceCdSyncS(int mode)
{
    if (mode == 0) {
        if (gCdvdDebugLevel > 0)
            printf("S cmd wait\n");
        while (sceSifCheckStatRpc(&gCdSCmdRpcClient.rpcd))
            ;
        return 0;
    }
    return sceSifCheckStatRpc(&gCdSCmdRpcClient.rpcd);
}

int scmd_prechk(void)
{
    int i, result;

    cmd_sem_init();
    result = PollSema(gCdvdSCmdSema);
    if (gCdvdSCmdSema != result)
        return 0;
    ReferThreadStatus(gCdvdCallerThreadId, &gCdvdCallerThreadStatus);
    if (sceCdSyncS(1)) {
        SignalSema(gCdvdSCmdSema);
        return 0;
    }
    sceSifInitRpc(0);
    if (gCdvdSCmdBindStatus < 0) {
        for (;;) {
            if (sceSifBindRpc(&gCdSCmdRpcClient, CDVD_SERVICE_S_COMMAND, 0) < 0) {
                if (gCdvdDebugLevel > 0)
                    printf("Libcdvd bind err S cmd\n");
                i = SIF_RPC_RETRY_DELAY;
                while (i--)
                    ;
                continue;
            }
            if (gCdSCmdRpcClient.serve) {
                gCdvdSCmdBindStatus = 0;
                break;
            }
            i = SIF_RPC_RETRY_DELAY;
            while (i--)
                ;
        }
    }
    return 1;
}

int sceCdInit(int mode)
{
    int i;

    if (sceCdSyncS(1))
        return 0;
    sceSifInitRpc(0);
    gCdvdCallerThreadId = GetThreadId();
    gCdvdSearchFileBindStatus = -1;
    gCdvdNCmdBindStatus = -1;
    gCdvdUnusedBindStatus1 = -1;
    gCdvdSCmdBindStatus = -1;
    gCdvdDiskReadyBindStatus = -1;
    gCdvdUnusedBindStatus2 = -1;
    gCdvdInitBindStatus = -1;
    for (;;) {
        if (sceSifBindRpc(&gCdInitRpcClient, CDVD_SERVICE_INIT, 0) < 0) {
            if (gCdvdDebugLevel > 0)
                printf("Libcdvd bind err CD_Init\n");
            i = SIF_RPC_RETRY_DELAY;
            while (i--)
                ;
            continue;
        }
        if (gCdInitRpcClient.serve) {
            gCdvdInitBindStatus = 0;
            break;
        }
        i = SIF_RPC_RETRY_DELAY;
        while (i--)
            ;
    }
    gCdvdInitMode = mode;
    sceSifWriteBackDCache(&gCdvdInitMode, sizeof(gCdvdInitMode));
    if (sceSifCallRpc(&gCdInitRpcClient, 0, 0, &gCdvdInitMode, sizeof(gCdvdInitMode), 0, 0,
                      0, 0) < 0)
        return 0;
    switch (mode) {
    case SCECdINIT:
    case SCECdINoD:
        break;
    case SCECdEXIT:
        if (gCdvdDebugLevel > 0)
            printf("Libcdvd Exit\n");
        cdvd_exit();
        return 1;
    }
    cmd_sem_init();
    return 1;
}

int sceCdDiskReady(int mode)
{
    int i, result;

    if (gCdvdDebugLevel > 0)
        printf("DiskReady 0\n");
    cmd_sem_init();
    result = PollSema(gCdvdSCmdSema);
    if (gCdvdSCmdSema != result)
        return CDVD_DISK_NOT_READY;
    if (sceCdSyncS(1)) {
        SignalSema(gCdvdSCmdSema);
        return CDVD_DISK_NOT_READY;
    }
    sceSifInitRpc(0);
    if (gCdvdDiskReadyBindStatus < 0) {
        for (;;) {
            if (sceSifBindRpc(&gCdDiskReadyRpcClient, CDVD_SERVICE_DISK_READY, 0) < 0) {
                if (gCdvdDebugLevel > 0)
                    printf("Libcdvd bind err CdDiskReady\n");
                i = SIF_RPC_RETRY_DELAY;
                while (i--)
                    ;
                continue;
            }
            if (gCdDiskReadyRpcClient.serve) {
                gCdvdDiskReadyBindStatus = 0;
                break;
            }
            i = SIF_RPC_RETRY_DELAY;
            while (i--)
                ;
        }
    }
    gCdDiskReadyRpcArgs[0] = mode;
    sceSifWriteBackDCache(gCdDiskReadyRpcArgs, 4);
    if (sceSifCallRpc(&gCdDiskReadyRpcClient, 0, 0, gCdDiskReadyRpcArgs, 4, gCdSCmdRpcReply, 4,
                      0, 0) < 0) {
        SignalSema(gCdvdSCmdSema);
        return CDVD_DISK_NOT_READY;
    }
    if (gCdvdDebugLevel > 0)
        printf("DiskReady ended\n");
    SignalSema(gCdvdSCmdSema);
    return *(int *)UNCACHED_ALIAS(gCdSCmdRpcReply);
}

int sceCdBreak(void)
{
    if (!scmd_prechk())
        return 0;
    if (sceSifCallRpc(&gCdSCmdRpcClient, CDVD_S_BREAK, 0, 0, 0, gCdSCmdRpcReply, 4, 0, 0) < 0) {
        SignalSema(gCdvdSCmdSema);
        return 0;
    }
    SignalSema(gCdvdSCmdSema);
    return *(int *)UNCACHED_ALIAS(gCdSCmdRpcReply);
}

int sceCdGetDiskType(void)
{
    if (!scmd_prechk())
        return 0;
    if (sceSifCallRpc(&gCdSCmdRpcClient, CDVD_S_GET_DISK_TYPE, 0, 0, 0, gCdSCmdRpcReply, 4,
                      0, 0) < 0) {
        SignalSema(gCdvdSCmdSema);
        return 0;
    }
    SignalSema(gCdvdSCmdSema);
    return *(int *)UNCACHED_ALIAS(gCdSCmdRpcReply);
}

int sceCdStatus(void)
{
    int status;
    if (!scmd_prechk())
        return -1;
    if (sceSifCallRpc(&gCdSCmdRpcClient, CDVD_S_STATUS, 0, 0, 0, gCdSCmdRpcReply, 4, 0, 0) < 0) {
        SignalSema(gCdvdSCmdSema);
        return -1;
    }
    status = *(int *)UNCACHED_ALIAS(gCdSCmdRpcReply);
    SignalSema(gCdvdSCmdSema);
    if (gCdvdDebugLevel >= 2)
        printf("status called\n");
    return status;
}

int sceCdGetError(void)
{
    if (!scmd_prechk())
        return -1;
    if (sceSifCallRpc(&gCdSCmdRpcClient, CDVD_S_GET_ERROR, 0, 0, 0, gCdSCmdRpcReply, 4,
                      0, 0) < 0) {
        SignalSema(gCdvdSCmdSema);
        return -1;
    }
    SignalSema(gCdvdSCmdSema);
    return *(int *)UNCACHED_ALIAS(gCdSCmdRpcReply);
}

int sceCdReadClock(sceCdCLOCK *rtc)
{
    int result;

    if (!scmd_prechk())
        return 0;
    if (gCdvdDebugLevel > 0)
        printf("Libcdvd call Clock read 1\n");
    if (sceSifCallRpc(&gCdSCmdRpcClient, CDVD_S_READ_CLOCK, 0, 0, 0, gCdSCmdRpcReply, 16,
                      0, 0) < 0) {
        SignalSema(gCdvdSCmdSema);
        return 0;
    }
    *rtc = *(sceCdCLOCK *)UNCACHED_ALIAS(&gCdSCmdRpcReply[1]);
    if (gCdvdDebugLevel > 0)
        printf("Libcdvd call Clock read 2\n");
    result = *(int *)UNCACHED_ALIAS(gCdSCmdRpcReply);
    SignalSema(gCdvdSCmdSema);
    return result;
}

int sceCdTrayReq(int param, unsigned int *trayCheck)
{
    int result;

    if (!scmd_prechk())
        return -1;
    gCdTrayReqRpcArgs[0] = param;
    sceSifWriteBackDCache(gCdTrayReqRpcArgs, 4);
    if (sceSifCallRpc(&gCdSCmdRpcClient, CDVD_S_TRAY_REQUEST, 0,
                      gCdTrayReqRpcArgs, 4, gCdSCmdRpcReply, 8, 0, 0) < 0) {
        SignalSema(gCdvdSCmdSema);
        return -1;
    }
    if (trayCheck)
        *trayCheck = *(unsigned int *)UNCACHED_ALIAS(&gCdSCmdRpcReply[1]);
    result = *(int *)UNCACHED_ALIAS(gCdSCmdRpcReply);
    SignalSema(gCdvdSCmdSema);
    return result;
}

int sceCdStInit(unsigned int sectors, unsigned int banks, unsigned int iopBuffer)
{
    return sceCdStream(sectors, banks, (unsigned char *)iopBuffer, CDVD_STREAM_INIT,
                       gCdvdDefaultStreamMode);
}

int sceCdStStart(unsigned int sector, sceCdRMode *mode)
{
    return sceCdStream(sector, 0, 0, CDVD_STREAM_START, mode);
}

int sceCdStSeek(unsigned int sector)
{
    return sceCdStream(sector, 0, 0, CDVD_STREAM_SEEK, gCdvdDefaultStreamMode);
}

int sceCdStStop(void)
{
    return sceCdStream(0, 0, 0, CDVD_STREAM_STOP, gCdvdDefaultStreamMode);
}

int sceCdStRead(unsigned int size, unsigned int *buffer, unsigned int mode, unsigned int *error)
{
    unsigned int count, result, err;
    unsigned int requested = size;
    unsigned char *start;

    if (gCdvdDebugLevel > 0)
        printf("sceCdStRead call read size= %d mode= %d\n", size, mode);
    sceSifWriteBackDCache(buffer, size << 11);
    start = (unsigned char *)buffer;
    count = 0;
    if (mode) {
        do {
            result = sceCdStream(0, requested - count, (unsigned char *)(buffer + (count << 9)),
                                 CDVD_STREAM_READ, gCdvdDefaultStreamMode);
            count += result & 0xffff;
            err = result >> 16;
            if (gCdvdDebugLevel > 0)
                printf("sceCdStRead BLK Read cur_size= %d req_size= %d err 0x%x\n", count,
                       requested, err);
        } while (count != requested && err == 0);
        if (gCdvdDebugLevel > 0)
            printf("sceCdStRead BLK Read Ended\n");
        *error = err;
    } else {
        result = sceCdStream(0, size, (unsigned char *)buffer, CDVD_STREAM_READ,
                             gCdvdDefaultStreamMode);
        count = result & 0xffff;
        err = result >> 16;
        *error = err;
    }
    SyncDCache(buffer, start + (count << 11));
    return count;
}

int sceCdStStat(void)
{
    if (gCdvdDebugLevel > 0)
        printf("sceCdStStat call\n");
    return sceCdStream(0, 0, 0, CDVD_STREAM_STATUS, gCdvdDefaultStreamMode);
}

int sceCdStream(int sector, int count, unsigned char *data, int command, sceCdRMode *mode)
{
    int result;

    if (!ncmd_prechk())
        return 0;
    if (gCdvdDebugLevel > 0)
        printf("call cdreadstm call\n");
    gCdStreamRequest.sector = sector;
    gCdStreamRequest.count = count;
    gCdStreamRequest.data = data;
    gCdStreamRequest.command = command;
    if (mode) {
        gCdStreamRequest.mode.trycount = mode->trycount;
        gCdStreamRequest.mode.spindlctrl = mode->spindlctrl;
        gCdStreamRequest.mode.datapattern = mode->datapattern;
    }
    if (gCdvdDebugLevel > 0)
        printf("call cdreadstm cmd\n");
    sceSifWriteBackDCache(&gCdStreamRequest, sizeof(gCdStreamRequest));
    if (sceSifCallRpc(&gCdvdNCmdRpcClient, CDVD_N_STREAM, 0,
                      &gCdStreamRequest, sizeof(gCdStreamRequest), gCdvdNCmdRpcReply, 4,
                      0, 0) < 0) {
        SignalSema(gCdvdNCmdSema);
        return 0;
    }
    if (gCdvdDebugLevel > 0)
        printf("cdread end\n");
    result = *(int *)UNCACHED_ALIAS(gCdvdNCmdRpcReply);
    SignalSema(gCdvdNCmdSema);
    return result;
}

ee_u64 _type2id(unsigned int type, int channel)
{
    ee_u64 code = 0;
    int shift = 0;
    if (type < MPEG_STREAM_TYPE_COUNT) {
        switch (gMpegStreamCodeTable[type].mask) {
        case MPEG_STREAM_MASK_FULL:
            shift = 0;
            break;
        case MPEG_STREAM_MASK_SUBSTREAM:
            shift = 24;
            break;
        case MPEG_STREAM_MASK_STREAM_ID:
            shift = 32;
            break;
        }
        code = gMpegStreamCodeTable[type].id | ((ee_u64)channel << shift);
    }
    return code;
}
