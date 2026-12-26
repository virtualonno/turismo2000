/* The uninitialized data of the game, and of libpad, libcdvd, libmpeg and the client of the sound
 * driver. Records that only one unit knows are plain bytes here.
 * Section: .bss (0x002B3248..0x006ED600, 4432824 bytes)
 */

#include "pad_internal.h"
#include "sound_driver.h"

struct GameRuntimeBss {
    int frameTableObject[6];                    /* of crtbegin.c, for the exception handling */
    unsigned char cdCallbackThreadStack[8192];
    unsigned char unused8216[32];
    unsigned char bootDmaPacketBuffers[2][0x200000];
    unsigned char frameThreadStack[0x18000];
    int raceMusicFile[8];                       /* sceCdlFILE */
    struct Sequence menuSequence;
    int raceHeap[6];                            /* pdistd::Allocator */
    unsigned char raceInputRecording[87128];
    unsigned char spu2StartupData[24];
    unsigned char padDmaBuffers[2][4][256];
    unsigned char volumeDirectory[4096];
    unsigned char unused4394888[48];
    unsigned char moviePadBuffer[256];
    unsigned char movieDisplayList[8192];
    float particleFieldCentre[4];
    float environmentMatrix[16];

    /* libpad */
    int padRpcClients[2][10];                   /* sceSifClientData */
    struct PadSlot padSlots[2][8];
    int padRpcBuffer[32];
    int unused4403928[8];

    /* libcdvd */
    int cdvdCallerThreadId;
    int unused4403964;
    int cdvdCallerThreadStatus[12];             /* struct ThreadParam */
    int cdvdCallbackThreadParams[12];           /* struct ThreadParam */
    int unused4404064[6];
    int cdvdNCmdRpcReply[24];
    unsigned char cdvdSearchFileRequest[352];   /* struct CdSearchFileRequest */
    int cdvdSearchFileResult[16];
    int cdvdNCmdRpcClient[10];                  /* sceSifClientData */
    int cdvdSearchFileRpcClient[10];            /* sceSifClientData */
    int unused4404680[12];
    unsigned char cdReadCallbackBuffer[144];    /* struct CdReadEdges */
    unsigned int cdReadRpcArgs[8];
    unsigned int cdReadPosition[4];
    unsigned int cdGetTocRpcArgs[16];
    unsigned char cdTocBuffer[2064];
    unsigned int cdSeekLbn[12];
    int cdSCmdRpcReply[264];
    int cdSCmdRpcClient[10];                    /* sceSifClientData */
    int cdInitRpcClient[10];                    /* sceSifClientData */
    int cdDiskReadyRpcClient[10];               /* sceSifClientData */
    int unusedRpcClients[3][10];                /* sceSifClientData */
    int cdvdInitMode[4];
    int cdDiskReadyRpcArgs[4];
    int cdTrayReqRpcArgs[4];
    int cdStreamRequest[16];                    /* struct CdStreamRequest */

    /* libmpeg */
    unsigned long mpegReferenceDmaTags[64];     /* gMpegReferenceDmaTags has the address */
    unsigned long mpegInputDmaTags[304];

    /* sound_rpc.c */
    unsigned int spu2Request[16];
    unsigned char spu2CallbackStack[4096];
    unsigned char unused4415608[256];
    unsigned int spu2CallbackData[16];
    unsigned int cdStreamServiceRequest[64];
    unsigned int cdStreamCallbackData[64];
    unsigned char cdStreamCallbackStack[16384];
};

struct GameRuntimeBss g_gameRuntimeBss __attribute__((section(".bss"), aligned(8)));

__asm__(".globl g_frameTableObject\ng_frameTableObject = g_gameRuntimeBss + 0\n");
__asm__(".globl g_cdCallbackThreadStack\ng_cdCallbackThreadStack = g_gameRuntimeBss + 24\n");
__asm__(".globl g_bootDmaPacketBufferA\ng_bootDmaPacketBufferA = g_gameRuntimeBss + 8248\n");
__asm__(".globl g_bootDmaPacketBufferB\ng_bootDmaPacketBufferB = g_gameRuntimeBss + 2105400\n");
__asm__(".globl g_frameThreadStack\ng_frameThreadStack = g_gameRuntimeBss + 4202552\n");
__asm__(".globl g_raceMusicFile\ng_raceMusicFile = g_gameRuntimeBss + 4300856\n");
__asm__(".globl g_menuSequence\ng_menuSequence = g_gameRuntimeBss + 4300888\n");
__asm__(".globl g_raceHeap\ng_raceHeap = g_gameRuntimeBss + 4301568\n");
__asm__(".globl g_raceInputRecording\ng_raceInputRecording = g_gameRuntimeBss + 4301592\n");
__asm__(".globl g_spu2StartupData\ng_spu2StartupData = g_gameRuntimeBss + 4388720\n");
__asm__(".globl g_padDmaBuffers\ng_padDmaBuffers = g_gameRuntimeBss + 4388744\n");
__asm__(".globl g_volumeDirectory\ng_volumeDirectory = g_gameRuntimeBss + 4390792\n");
__asm__(".globl g_moviePadBuffer\ng_moviePadBuffer = g_gameRuntimeBss + 4394936\n");
__asm__(".globl g_movieDisplayList\ng_movieDisplayList = g_gameRuntimeBss + 4395192\n");
__asm__(".globl g_particleFieldCentre\ng_particleFieldCentre = g_gameRuntimeBss + 4403384\n");
__asm__(".globl gEnvironmentMatrix\ngEnvironmentMatrix = g_gameRuntimeBss + 4403400\n");
__asm__(".globl gPadRpcClients\ngPadRpcClients = g_gameRuntimeBss + 4403464\n");
__asm__(".globl gPadSlots\ngPadSlots = g_gameRuntimeBss + 4403544\n");
__asm__(".globl gPadRpcBuffer\ngPadRpcBuffer = g_gameRuntimeBss + 4403800\n");
__asm__(".globl gCdvdCallerThreadId\ngCdvdCallerThreadId = g_gameRuntimeBss + 4403960\n");
__asm__(".globl gCdvdCallerThreadStatus\ngCdvdCallerThreadStatus = g_gameRuntimeBss + 4403968\n");
__asm__(".globl gCdvdCallbackThreadParams\ngCdvdCallbackThreadParams = g_gameRuntimeBss + 4404016\n");
__asm__(".globl gCdvdNCmdRpcReply\ngCdvdNCmdRpcReply = g_gameRuntimeBss + 4404088\n");
__asm__(".globl gCdvdSearchFileRequest\ngCdvdSearchFileRequest = g_gameRuntimeBss + 4404184\n");
__asm__(".globl gCdvdSearchFileResult\ngCdvdSearchFileResult = g_gameRuntimeBss + 4404536\n");
__asm__(".globl gCdvdNCmdRpcClient\ngCdvdNCmdRpcClient = g_gameRuntimeBss + 4404600\n");
__asm__(".globl gCdvdSearchFileRpcClient\ngCdvdSearchFileRpcClient = g_gameRuntimeBss + 4404640\n");
__asm__(".globl gCdReadCallbackBuffer\ngCdReadCallbackBuffer = g_gameRuntimeBss + 4404728\n");
__asm__(".globl gCdReadRpcArgs\ngCdReadRpcArgs = g_gameRuntimeBss + 4404872\n");
__asm__(".globl gCdReadPosition\ngCdReadPosition = g_gameRuntimeBss + 4404904\n");
__asm__(".globl gCdGetTocRpcArgs\ngCdGetTocRpcArgs = g_gameRuntimeBss + 4404920\n");
__asm__(".globl gCdTocBuffer\ngCdTocBuffer = g_gameRuntimeBss + 4404984\n");
__asm__(".globl gCdSeekLbn\ngCdSeekLbn = g_gameRuntimeBss + 4407048\n");
__asm__(".globl gCdSCmdRpcReply\ngCdSCmdRpcReply = g_gameRuntimeBss + 4407096\n");
__asm__(".globl gCdSCmdRpcClient\ngCdSCmdRpcClient = g_gameRuntimeBss + 4408152\n");
__asm__(".globl gCdInitRpcClient\ngCdInitRpcClient = g_gameRuntimeBss + 4408192\n");
__asm__(".globl gCdDiskReadyRpcClient\ngCdDiskReadyRpcClient = g_gameRuntimeBss + 4408232\n");
__asm__(".globl gCdvdInitMode\ngCdvdInitMode = g_gameRuntimeBss + 4408392\n");
__asm__(".globl gCdDiskReadyRpcArgs\ngCdDiskReadyRpcArgs = g_gameRuntimeBss + 4408408\n");
__asm__(".globl gCdTrayReqRpcArgs\ngCdTrayReqRpcArgs = g_gameRuntimeBss + 4408424\n");
__asm__(".globl gCdStreamRequest\ngCdStreamRequest = g_gameRuntimeBss + 4408440\n");
__asm__(".globl gMpegInputDmaTags\ngMpegInputDmaTags = g_gameRuntimeBss + 4409016\n");
__asm__(".globl g_spu2Request\ng_spu2Request = g_gameRuntimeBss + 4411448\n");
__asm__(".globl g_spu2CallbackStack\ng_spu2CallbackStack = g_gameRuntimeBss + 4411512\n");
__asm__(".globl g_spu2CallbackData\ng_spu2CallbackData = g_gameRuntimeBss + 4415864\n");
__asm__(".globl g_cdStreamRequest\ng_cdStreamRequest = g_gameRuntimeBss + 4415928\n");
__asm__(".globl g_cdStreamCallbackData\ng_cdStreamCallbackData = g_gameRuntimeBss + 4416184\n");
__asm__(".globl g_cdStreamCallbackStack\ng_cdStreamCallbackStack = g_gameRuntimeBss + 4416440\n");
