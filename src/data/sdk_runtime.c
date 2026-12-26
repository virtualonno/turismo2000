/* Version tags, variables and tables of libpad, libcdvd, libmpeg and libipu, then the clients of
 * the sound driver and of the disc stream.
 * Section: .data (0x0029EF58..0x0029F970, 2584 bytes)
 */

#include "mpeg_decode.h"

extern const char kPadStateDisconnect[], kPadStateNone[], kPadStateFindCtpOne[];
extern const char kPadStateExecCmd[], kPadStateStable[], kPadStateError[];
extern const char kPadRequestComplete[], kPadRequestFailed[], kPadRequestBusy[];

extern MpegPredictor _rix_000, _rix_001, _rix_010, _rix_011,
    _rix_100, _rix_101, _rix_110, _rix_111;
extern MpegPredictor _ri0_000, _ri0_001, _ri0_010, _ri0_011,
    _ri0_100, _ri0_101, _ri0_110, _ri0_111;

struct SdkTables {
    char padVersion[16];
    const char *padStateNames[8];
    const char *padRequestStateNames[3];
    int unused60;

    char cdvdVersion[16];
    int cdvdDebugLevel;
    int cdvdCallbackThreadId;
    int cdvdNCmdSema, cdvdSCmdSema, cdvdCallbackSema;
    int cdvdCallbackPending;
    int cdvdSearchFileBindStatus, cdvdNCmdBindStatus, cdvdUnusedBindStatus1;
    int cdvdSCmdBindStatus, cdvdDiskReadyBindStatus, cdvdUnusedBindStatus2;
    int cdvdInitBindStatus;
    void (*cdvdCallback)(int);
    int cdvdActiveCommand, cdvdCallbackCommand;
    unsigned char cdvdDefaultStreamMode[4];     /* sceCdRMode */

    MpegStreamCode mpegStreamCodes[MPEG_STREAM_TYPE_COUNT];
    unsigned char mpegPesFlagBitCounts[16];
    char mpegVersion[16];
    MpegRefImage mpegRefImage[3], mpegTopRefImage[3], mpegBottomRefImage[3];
    unsigned char unused1280[40];
    unsigned char mpegDefaultIntraMatrix[64], mpegDefaultNonIntraMatrix[64];
    int mpegMotionFCodes[4];
    int mpegFrameCenterHorizontal[4], mpegFrameCenterVertical[4];
    MpegMacroblockQueue mpegMacroblockQueue;
    MpegPredictor *mpegLumaPredictors[8], *mpegChromaPredictors[8];
    unsigned int mpegPictureFieldCounts[16];
    int mpegCommandMovesStream[10];
    void (*mpegExtensionHandlers[11])(void);
    int unused2356;
    MpegCscTransfer mpegCscTransfer;

    char ipuVersion[16];
    unsigned char ipuInitialIntraMatrix[64];
    unsigned char ipuInitialNonIntraMatrix[16];     /* a quarter, all of it is alike */
    unsigned short ipuInitialClut[16];

    int spu2Client[10];                         /* sceSifClientData */
    int cdStreamClient[10];                     /* sceSifClientData */
};

struct SdkTables gSdkTables __attribute__((section(".data"), aligned(4))) = {
    .padVersion = "PsIIlibpad  143",
    .padStateNames = {
        kPadStateDisconnect,
        kPadStateNone,
        kPadStateFindCtpOne,
        kPadStateNone,
        kPadStateNone,
        kPadStateExecCmd,
        kPadStateStable,
        kPadStateError
    },
    .padRequestStateNames = { kPadRequestComplete, kPadRequestFailed, kPadRequestBusy },

    .cdvdVersion = "PsIIlibcdvd 144",
    .cdvdNCmdSema = -1,
    .cdvdSCmdSema = -1,
    .cdvdCallbackSema = -1,
    .cdvdSearchFileBindStatus = -1,
    .cdvdNCmdBindStatus = -1,
    .cdvdUnusedBindStatus1 = -1,
    .cdvdSCmdBindStatus = -1,
    .cdvdDiskReadyBindStatus = -1,
    .cdvdUnusedBindStatus2 = -1,
    .cdvdInitBindStatus = -1,

    /* The five bytes behind the start code prefix: stream_id, then for a private stream the
       identifier in its data. */
    .mpegStreamCodes = {
        { 0xe000000000, 0xff00000000 },     /* video, MPEG */
        { 0xbdffc00000, 0xffffffffff },     /* video, IPU */
        { 0xbdffa00000, 0xffffffffff },     /* audio, PCM */
        { 0xbdffa10000, 0xffffffffff },     /* audio, ADPCM */
        { 0xbdff900000, 0xffffffffff },     /* data */
        { 0xc000000000, 0xff00000000 },     /* audio, MPEG */
        { 0xbd80000000, 0xffff000000 },     /* audio, AC-3 */
        { 0xbda0000000, 0xffff000000 },     /* audio, linear PCM */
        { 0xbd88000000, 0xffff000000 },     /* audio, DTS */
        { 0xbd90000000, 0xffff000000 }      /* audio, SDDS */
    },
    .mpegPesFlagBitCounts = { 0, 16, 8, 24, 8, 24, 16, 32, 24, 40, 32, 48, 32, 48, 40, 56 },
    .mpegVersion = "PsIIlibmpeg 14",
    .mpegDefaultIntraMatrix = {
        8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
        27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
        29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
        35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83
    },
    .mpegDefaultNonIntraMatrix = {
        16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
        16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
        16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
        16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16
    },
    .mpegLumaPredictors = {
        _rix_000, _rix_001, _rix_010, _rix_011, _rix_100, _rix_101, _rix_110, _rix_111
    },
    .mpegChromaPredictors = {
        _ri0_000, _ri0_001, _ri0_010, _ri0_011, _ri0_100, _ri0_101, _ri0_110, _ri0_111
    },
    .mpegPictureFieldCounts = { 2, 0, 2, 0, 2, 3, 2, 3, 0, 0, 0, 0, 2, 4, 0, 6 },
    .mpegCommandMovesStream = { 1, 1, 0, 0, 0, 1, 1, 1, 1, 1 },
    .mpegExtensionHandlers = {
        _unrecognizedExtension,
        _sequenceExtension,
        _sequenceDisplayExtension,
        _quantMatrixExtension,
        _copyrightExtension,
        _sequenceScalableExtension,
        _unrecognizedExtension,
        _pictureDisplayExtension,
        _pictureCodingExtension,
        _pictureSpatialScalableExtension,
        _pictureTemporalScalableExtension
    },

    .ipuVersion = "PsIIlibipu  14",
    .ipuInitialIntraMatrix = {
        8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
        27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
        29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
        35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83
    },
    .ipuInitialNonIntraMatrix = {
        16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16
    },
    /* Greys, and at 3, 8, 11 and 14 green, red, blue and white. */
    .ipuInitialClut = {
        0x0000, 0x0421, 0x0842, 0x03e0, 0x1084, 0x14a5, 0x18c6, 0x1ce7,
        0x001f, 0x2529, 0x294a, 0x7c00, 0x318c, 0x35ad, 0x7fff, 0x39ce
    }
};

__asm__(".globl gPadStateNames\ngPadStateNames = gSdkTables + 16\n");
__asm__(".globl gPadRequestStateNames\ngPadRequestStateNames = gSdkTables + 48\n");
__asm__(".globl gCdvdDebugLevel\ngCdvdDebugLevel = gSdkTables + 80\n");
__asm__(".globl gCdvdCallbackThreadId\ngCdvdCallbackThreadId = gSdkTables + 84\n");
__asm__(".globl gCdvdNCmdSema\ngCdvdNCmdSema = gSdkTables + 88\n");
__asm__(".globl gCdvdSCmdSema\ngCdvdSCmdSema = gSdkTables + 92\n");
__asm__(".globl gCdvdCallbackSema\ngCdvdCallbackSema = gSdkTables + 96\n");
__asm__(".globl gCdvdCallbackPending\ngCdvdCallbackPending = gSdkTables + 100\n");
__asm__(".globl gCdvdSearchFileBindStatus\ngCdvdSearchFileBindStatus = gSdkTables + 104\n");
__asm__(".globl gCdvdNCmdBindStatus\ngCdvdNCmdBindStatus = gSdkTables + 108\n");
__asm__(".globl gCdvdUnusedBindStatus1\ngCdvdUnusedBindStatus1 = gSdkTables + 112\n");
__asm__(".globl gCdvdSCmdBindStatus\ngCdvdSCmdBindStatus = gSdkTables + 116\n");
__asm__(".globl gCdvdDiskReadyBindStatus\ngCdvdDiskReadyBindStatus = gSdkTables + 120\n");
__asm__(".globl gCdvdUnusedBindStatus2\ngCdvdUnusedBindStatus2 = gSdkTables + 124\n");
__asm__(".globl gCdvdInitBindStatus\ngCdvdInitBindStatus = gSdkTables + 128\n");
__asm__(".globl gCdvdCallback\ngCdvdCallback = gSdkTables + 132\n");
__asm__(".globl gCdvdActiveCommand\ngCdvdActiveCommand = gSdkTables + 136\n");
__asm__(".globl gCdvdCallbackCommand\ngCdvdCallbackCommand = gSdkTables + 140\n");
__asm__(".globl gCdvdDefaultStreamMode\ngCdvdDefaultStreamMode = gSdkTables + 144\n");
__asm__(".globl gMpegStreamCodeTable\ngMpegStreamCodeTable = gSdkTables + 152\n");
__asm__(".globl gMpegPesFlagBitCounts\ngMpegPesFlagBitCounts = gSdkTables + 312\n");
__asm__(".globl gMpegRefImage0\ngMpegRefImage0 = gSdkTables + 344\n");
__asm__(".globl gMpegRefImage1\ngMpegRefImage1 = gSdkTables + 448\n");
__asm__(".globl gMpegRefImage2\ngMpegRefImage2 = gSdkTables + 552\n");
__asm__(".globl gMpegTopRefImage0\ngMpegTopRefImage0 = gSdkTables + 656\n");
__asm__(".globl gMpegTopRefImage1\ngMpegTopRefImage1 = gSdkTables + 760\n");
__asm__(".globl gMpegTopRefImage2\ngMpegTopRefImage2 = gSdkTables + 864\n");
__asm__(".globl gMpegBottomRefImage0\ngMpegBottomRefImage0 = gSdkTables + 968\n");
__asm__(".globl gMpegBottomRefImage1\ngMpegBottomRefImage1 = gSdkTables + 1072\n");
__asm__(".globl gMpegBottomRefImage2\ngMpegBottomRefImage2 = gSdkTables + 1176\n");
__asm__(".globl gMpegDefaultIntraMatrix\ngMpegDefaultIntraMatrix = gSdkTables + 1320\n");
__asm__(".globl gMpegDefaultNonIntraMatrix\ngMpegDefaultNonIntraMatrix = gSdkTables + 1384\n");
__asm__(".globl gMpegMotionFCodes\ngMpegMotionFCodes = gSdkTables + 1448\n");
__asm__(".globl gMpegFrameCenterHorizontal\ngMpegFrameCenterHorizontal = gSdkTables + 1464\n");
__asm__(".globl gMpegFrameCenterVertical\ngMpegFrameCenterVertical = gSdkTables + 1480\n");
__asm__(".globl gMpegMacroblockQueue\ngMpegMacroblockQueue = gSdkTables + 1496\n");
__asm__(".globl gMpegLumaPredictors\ngMpegLumaPredictors = gSdkTables + 2144\n");
__asm__(".globl gMpegChromaPredictors\ngMpegChromaPredictors = gSdkTables + 2176\n");
__asm__(".globl gMpegPictureFieldCounts\ngMpegPictureFieldCounts = gSdkTables + 2208\n");
__asm__(".globl gMpegCommandMovesStream\ngMpegCommandMovesStream = gSdkTables + 2272\n");
__asm__(".globl gMpegExtensionHandlers\ngMpegExtensionHandlers = gSdkTables + 2312\n");
__asm__(".globl gMpegCscTransfer\ngMpegCscTransfer = gSdkTables + 2360\n");
__asm__(".globl gIpuInitialMatrices\ngIpuInitialMatrices = gSdkTables + 2392\n");
__asm__(".globl gIpuInitialClut\ngIpuInitialClut = gSdkTables + 2472\n");
__asm__(".globl g_spu2Client\ng_spu2Client = gSdkTables + 2504\n");
__asm__(".globl g_cdStreamClient\ng_cdStreamClient = gSdkTables + 2544\n");
