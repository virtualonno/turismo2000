#include <stdarg.h>
#include "c_library.h"
#include "ee_kernel_calls.h"
#include "sif_internal.h"
#include "cd_stream.h"
#include "spu2_remote.h"

/* The library's sound chip client. */
sceSifClientData g_spu2Client = { { 0 } };
static unsigned int g_spu2Request[16] __attribute__((aligned(64)));
static unsigned char g_spu2CallbackStack[4096] __attribute__((aligned(16)));
static unsigned char g_spu2ReservedReplyBuffer[256] __attribute__((aligned(64)));
static unsigned int g_spu2CallbackData[16] __attribute__((aligned(64)));

/* The client of cdstream.irx. */
sceSifClientData g_cdStreamClient = { { 0 } };
static unsigned int g_cdStreamRequest[16] __attribute__((aligned(64)));
static unsigned int g_cdStreamReservedBuffer[48] __attribute__((aligned(64)));
static unsigned int g_cdStreamCallbackData[64] __attribute__((aligned(64)));
static unsigned char g_cdStreamCallbackStack[16384] __attribute__((aligned(64)));

enum { /* RPC servers; the callback servers run on this side */
    SPU2_SERVER = 0x80000601,
    SPU2_CALLBACK_SERVER = 0x80000603,
    CD_STREAM_SERVER = 0x32303030,
    CD_STREAM_CALLBACK_SERVER = 0x30303032
};

int sceSpu2RemoteInit(void);
sceSifEndFunc sceSpu2RemoteCallBack(sceSifEndFunc function);
int sceSpu2CallbackInit(int priority);
void _spuCBThread(void *arg);
void *_spuCB(unsigned int command, void *buffer, int size);
void runCdStreamCallbackThread(void *arg);
void *dispatchCdStreamCallback(unsigned int command, void *buffer, int size);
int setCdStreamEndFunction(sceSifEndFunc function);

int sceSpu2RemoteInit(void)
{
    int delay;

    sceSifInitRpc(0);
    do {
        if (sceSifBindRpc(&g_spu2Client, SPU2_SERVER, 0) < 0) {
            /* Bind errors are fatal; only a missing server is retried. */
            printf("error \n");
            for (;;)
                ;
        }
        delay = 10000;
        while (delay--)
            ;
    } while (!g_spu2Client.serve);
    FlushCache(0);
    sceSpu2Remote(1, SPU2_INIT);
    return 1;
}

static sceSifEndFunc g_spu2EndFunction __attribute__((aligned(8))) = 0;
void (*g_spu2Event1Callback)(int, int) = 0;
void (*g_spu2Event2Callback)(int) = 0;
void (*g_spu2Event3Callback)(int, int) = 0;
void (*g_spu2Event4Callback)(void) = 0;
void (*g_spu2Event5Callback)(void) = 0;
void (*g_spu2Event6Callback)(void) = 0;
static sceSifEndFunc g_cdStreamEndFunction = 0;
static unsigned int g_cdStreamRpcMode = 0;
void (*g_cdStreamCallback)(void) = 0;

/* function runs at the end of the calls that don't wait. Declared returning
   sceSifEndFunc per <librspu2.h>, but RTL 1.0 falls off the end without returning. */
sceSifEndFunc sceSpu2RemoteCallBack(sceSifEndFunc function)
{
    g_spu2EndFunction = function;
}

/* The highest digit of a command says what its first argument is: an address to
   store the answer at (6), or the address of a record to send (7). */
int sceSpu2Remote(int sync, ...)
{
    va_list ap;
    int command;
    int i, result;
    /* The frame reserves one quadword. Its use is uncertain: the
       16-byte reply actually comes back in the shared request buffer. */
    unsigned int reply[4];
    sceSifEndFunc callback = 0;

    g_spu2Request[0] = (unsigned int)g_spu2Request;
    va_start(ap, sync);
    command = va_arg(ap, int);
    for (i = 1; i <= 6; ++i)
        g_spu2Request[i] = va_arg(ap, unsigned int);
    va_end(ap);
    if (!sync) {
        sync = SIF_RPCM_NOWAIT;
        callback = g_spu2EndFunction;
    } else {
        sync = 0;
    }
    /* The server needn't know of the first three callbacks. */
    if (command >= SPU2_SET_EVENT5_CALLBACK) {
        if (command == SPU2_SET_EVENT1_CALLBACK) {
            g_spu2Event1Callback = (void (*)(int, int))g_spu2Request[1];
            return 0;
        } else if (command == SPU2_SET_EVENT2_CALLBACK) {
            g_spu2Event2Callback = (void (*)(int))g_spu2Request[1];
            return 0;
        } else if (command == SPU2_SET_EVENT3_CALLBACK) {
            g_spu2Event3Callback = (void (*)(int, int))g_spu2Request[1];
            return 0;
        } else if (command == SPU2_SET_EVENT5_CALLBACK) {
            g_spu2Event5Callback = (void (*)(void))g_spu2Request[1];
        } else if (command == SPU2_SET_EVENT4_CALLBACK) {
            g_spu2Event4Callback = (void (*)(void))g_spu2Request[1];
        } else if (command == SPU2_SET_EVENT6_CALLBACK) {
            g_spu2Event6Callback = (void (*)(void))g_spu2Request[1];
        }
    } else if (command == 0x6240) {     /* also sends the word that the answer replaces */
        g_spu2Request[2] = *(unsigned int *)g_spu2Request[1];
    }
    if (command == SPU2_SET_VOICES)
        sceSifCallRpc(&g_spu2Client, command, sync,
                      (struct Spu2VoiceAttributes *)g_spu2Request[1],
                      g_spu2Request[2] * sizeof(struct Spu2VoiceAttributes),
                      0, 0, callback, (unsigned int *)g_spu2Request[0]);
    else if ((command & 0xf000) == 0x6000)
        sceSifCallRpc(&g_spu2Client, command, sync, g_spu2Request, sizeof(g_spu2Request),
                      (unsigned int *)g_spu2Request[1], 64, callback,
                      (unsigned int *)g_spu2Request[1]);
    else if ((command & 0xf000) == 0x7000)
        sceSifCallRpc(&g_spu2Client, command, sync, (unsigned int *)g_spu2Request[1], 64,
                      0, 0, callback, (unsigned int *)g_spu2Request[0]);
    else {
        sceSifCallRpc(&g_spu2Client, command, sync, g_spu2Request, sizeof(g_spu2Request),
                      g_spu2Request, sizeof(reply), callback, g_spu2Request);
        result = g_spu2Request[0];
    }
    /* The other RPC paths leave the return word indeterminate. */
    return result;
}

int sceSpu2CallbackInit(int priority)
{
    struct ThreadParam thread;

    sceSpu2Remote(1, SPU2_START_CALLBACKS);
    thread.entry = _spuCBThread;
    thread.stack = g_spu2CallbackStack;
    thread.stackSize = sizeof(g_spu2CallbackStack);
    thread.initPriority = priority;
    thread.gpReg = &_gp;
    thread.option = CreateThread(&thread);
    if (StartThread(thread.option, 0) < 0)
        return -1;
    return thread.option;
}

void _spuCBThread(void *arg)
{
    sceSifQueueData queue;
    sceSifServeData server;

    sceSifInitRpc(0);
    sceSifSetRpcQueue(&queue, GetThreadId());
    sceSifRegisterRpc(&server, SPU2_CALLBACK_SERVER, _spuCB, g_spu2CallbackData, 0, 0, &queue);
    sceSifRpcLoop(&queue);
}

void *_spuCB(unsigned int command, void *buffer, int size)
{
    int *event = (int *)buffer;
    switch (event[0]) {
    case 1:
        g_spu2Event1Callback(event[1], event[2]);
        break;
    case 2:
        g_spu2Event2Callback(event[1]);
        break;
    case 3:
        g_spu2Event3Callback(event[1], event[2]);
        break;
    case 4:
        g_spu2Event4Callback();
        break;
    case 5:
        g_spu2Event5Callback();
        break;
    case 6:
        g_spu2Event6Callback();
        break;
    }
    return 0;
}

int callCdStream(unsigned int command, unsigned int first, unsigned int second,
                 unsigned int third)
{
    g_cdStreamRequest[0] = command;
    g_cdStreamRequest[1] = first;
    g_cdStreamRequest[2] = second;
    g_cdStreamRequest[3] = third;
    if (command == CD_STREAM_SET_CALLBACK)
        g_cdStreamCallback = (void (*)(void))first;
    FlushCache(0);
    sceSifCallRpc(&g_cdStreamClient, command, g_cdStreamRpcMode,
                  g_cdStreamRequest, sizeof(g_cdStreamRequest),
                  g_cdStreamRequest, sizeof(g_cdStreamRequest),
                  g_cdStreamEndFunction, g_cdStreamRequest);
    return g_cdStreamRequest[0];
}

void runCdStreamCallbackThread(void *arg)
{
    sceSifQueueData queue;
    sceSifServeData server;

    sceSifSetRpcQueue(&queue, GetThreadId());
    sceSifRegisterRpc(&server, CD_STREAM_CALLBACK_SERVER, dispatchCdStreamCallback,
                      g_cdStreamCallbackData, 0, 0, &queue);
    sceSifRpcLoop(&queue);
}

void *dispatchCdStreamCallback(unsigned int command, void *buffer, int size)
{
    if (*(unsigned int *)buffer == 1)
        g_cdStreamCallback();
    return 0;
}

/* function runs at the end of every call. */
int setCdStreamEndFunction(sceSifEndFunc function)
{
    g_cdStreamEndFunction = function;
    return 0;
}

int initializeCdStream(int callbackPriority)
{
    struct ThreadParam thread;
    int delay;

    sceSifInitRpc(0);
    do {
        if (sceSifBindRpc(&g_cdStreamClient, CD_STREAM_SERVER, 0) < 0) {
            printf("bind error \n");
            return -1;
        }
        delay = 10000;
        while (delay--)
            ;
    } while (!g_cdStreamClient.serve);
    FlushCache(0);
    callCdStream(CD_STREAM_START_CALLBACKS, 0, 0, 0);

    thread.entry = runCdStreamCallbackThread;
    thread.stack = g_cdStreamCallbackStack;
    thread.stackSize = sizeof(g_cdStreamCallbackStack);
    thread.initPriority = callbackPriority;
    thread.gpReg = &_gp;
    /* After creation the option slot holds the ID across StartThread. */
    thread.option = CreateThread(&thread);
    StartThread(thread.option, 0);
    return thread.option;
}

int isCdStreamBusy(void)
{
    return sceSifCheckStatRpc(&g_cdStreamClient.rpcd);
}

void setCdStreamNoWait(unsigned int enabled)
{
    g_cdStreamRpcMode = enabled & SIF_RPCM_NOWAIT;
}

int resetCdStream(unsigned int mode)
{
    return callCdStream(CD_STREAM_RESET, mode, 0, 0);
}

int setCdStreamOutputVolume(unsigned int output, unsigned int left, unsigned int right)
{
    return callCdStream(CD_STREAM_SET_OUTPUT_VOLUME, output, left, right);
}

int setCdStreamVolume(unsigned int stream, unsigned int left, unsigned int right)
{
    return callCdStream(CD_STREAM_SET_VOLUME, stream, left, right);
}

int setCdStreamBufferSize(unsigned int size)
{
    return callCdStream(CD_STREAM_SET_BUFFER_SIZE, size, 0, 0);
}

int openCdStream(unsigned int size, unsigned int sector)
{
    return callCdStream(CD_STREAM_OPEN, size, sector, 0);
}

int playCdStream(unsigned int stream)
{
    return callCdStream(CD_STREAM_PLAY, stream, 0, 0);
}

int stopCdStream(unsigned int stream)
{
    return callCdStream(CD_STREAM_STOP, stream, 0, 0);
}

/* Nothing calls this, so what the command does is not known. */
int sendCdStreamCommand1012(unsigned int argument)
{
    return callCdStream(0x1012, argument, 0, 0);
}
