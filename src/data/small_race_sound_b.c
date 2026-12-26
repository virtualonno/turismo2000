/* Small data of the units from the steering to the movie player.
 * Section: .sdata (0x002B2A98..0x002B2C48, 432 bytes)
 */
#include "vtable.h"

struct SteeringSmallData {
    int headingSpring[2], headingDamping[2];        /* Q12; the second is unused */
    char differentialTypeCodes[8];
    int steerErrorGain, steerVelocityDamping, steerCenteringGain;       /* Q12 */
    int angleTablesReady;
};

struct SoundSmallData {
    struct HeaderStrings soundDriverHeaderStrings;
    int soundInitialized;
    int sequencerInitialized;
    unsigned int soundUpdateCount;
    int unused72;
    unsigned int nextSampleAddress;
    unsigned int soundBankMemory, soundBankMemorySize;
    struct HeaderStrings volumeHeaderStrings;
    int volumeSector;
};

struct ModelSmallData {
    struct PaddedHeaderStrings carModelHeaderStrings[3];
    struct HeaderStrings meshHeaderStrings;
    struct CarModelArchive *carModels;
    unsigned int meshReflectionEnabled, meshDepthBiasEnabled, meshSecondPassEnabled;
    int meshRejectClipFlag;
    struct HeaderStrings materialHeaderStrings;
    struct MaterialCallback *activeMaterialCallback;
    int materialTextureBank;                                            /* -1 is none */
};

struct MovieSmallData {
    int verbosity;
    char exprFalse[8] __attribute__((aligned(8)));
    char wakePlayer[8];
    char exprReadBuf[8];
    char exprMpeg[8];
    char yieldEnter[8];
    char yieldExit[8];
    char demuxEnter[8];
    char demuxExit[8];
    char end[4][8];
    int foreground;
    int defaultThread;
    int videoDecThread;
    int threadPriority;
    int displayVerbosity;
    struct displayMpegPath3 *activeDisplay;
    int textureStarted;
    int audioDecVerbosity;
    int videoDecVerbosity;
    unsigned char sequenceEndCode[4] __attribute__((aligned(8)));
    char currentThreadFormat[8] __attribute__((aligned(8)));
    char otherThreadFormat[8];
    char progressDot[8];
};

struct SteeringToMovieSmallData {
    struct SteeringSmallData steering;
    struct SoundSmallData sound;
    struct ModelSmallData models;
    struct MovieSmallData movie __attribute__((aligned(8)));
};

struct SteeringToMovieSmallData g_steeringToMovieSmallData
    __attribute__((section(".sdata"), aligned(8))) = {
    {
        { 30 << 12, 100 << 12 }, { 10 << 12, 20 << 12 },
        { 'f', 'r', 'n', 'm', 'h', 'v', 'y', 't' },
        100 << 12, 5 << 12, 50 << 12,
        0
    },
    {
        HEADER_STRINGS,
        0,
        0,
        0,
        0,
        0x5040,
        0, 0,
        HEADER_STRINGS,
        0
    },
    {
        {
            PADDED_HEADER_STRINGS,
            PADDED_HEADER_STRINGS,
            PADDED_HEADER_STRINGS
        },
        HEADER_STRINGS,
        0,
        1, 0, 0,
        0,
        HEADER_STRINGS,
        0,
        -1
    },
    {
        0,
        "0",
        "h\n",
        "readBuf",
        "mpeg",
        "*\n",
        "+\n",
        "demux<=",
        "demux=>",
        { "end1\n", "end2\n", "end3\n", "end4\n" },
        0,
        0,
        0,
        0,
        1,
        0,
        0,
        0,
        1,
        { 0x00, 0x00, 0x01, 0xb7 },
        "[%d]*\n",
        "[%d]\n",
        ".\n"
    }
};

__asm__(".globl g_headingSpring\ng_headingSpring = g_steeringToMovieSmallData + 0\n");
__asm__(".globl g_headingDamping\ng_headingDamping = g_steeringToMovieSmallData + 8\n");
__asm__(".globl g_differentialTypeCodes\ng_differentialTypeCodes = g_steeringToMovieSmallData + 16\n");
__asm__(".globl g_steerErrorGain\ng_steerErrorGain = g_steeringToMovieSmallData + 24\n");
__asm__(".globl g_steerVelocityDamping\ng_steerVelocityDamping = g_steeringToMovieSmallData + 28\n");
__asm__(".globl g_steerCenteringGain\ng_steerCenteringGain = g_steeringToMovieSmallData + 32\n");
__asm__(".globl g_angleTablesReady\ng_angleTablesReady = g_steeringToMovieSmallData + 36\n");
__asm__(".globl g_soundInitialized\ng_soundInitialized = g_steeringToMovieSmallData + 60\n");
__asm__(".globl g_sequencerInitialized\ng_sequencerInitialized = g_steeringToMovieSmallData + 64\n");
__asm__(".globl g_soundUpdateCount\ng_soundUpdateCount = g_steeringToMovieSmallData + 68\n");
__asm__(".globl g_nextSampleAddress\ng_nextSampleAddress = g_steeringToMovieSmallData + 76\n");
__asm__(".globl g_soundBankMemory\ng_soundBankMemory = g_steeringToMovieSmallData + 80\n");
__asm__(".globl g_soundBankMemorySize\ng_soundBankMemorySize = g_steeringToMovieSmallData + 84\n");
__asm__(".globl g_volumeSector\ng_volumeSector = g_steeringToMovieSmallData + 108\n");
__asm__(".globl g_carModels\ng_carModels = g_steeringToMovieSmallData + 204\n");
__asm__(".globl g_meshReflectionEnabled\ng_meshReflectionEnabled = g_steeringToMovieSmallData + 208\n");
__asm__(".globl g_meshDepthBiasEnabled\ng_meshDepthBiasEnabled = g_steeringToMovieSmallData + 212\n");
__asm__(".globl g_meshSecondPassEnabled\ng_meshSecondPassEnabled = g_steeringToMovieSmallData + 216\n");
__asm__(".globl g_meshRejectClipFlag\ng_meshRejectClipFlag = g_steeringToMovieSmallData + 220\n");
__asm__(".globl g_activeMaterialCallback\ng_activeMaterialCallback = g_steeringToMovieSmallData + 244\n");
__asm__(".globl g_materialTextureBank\ng_materialTextureBank = g_steeringToMovieSmallData + 248\n");
__asm__(".globl g_movieVerbosity\ng_movieVerbosity = g_steeringToMovieSmallData + 256\n");
__asm__(".globl kExprFalse\nkExprFalse = g_steeringToMovieSmallData + 264\n");
__asm__(".globl kMsgWakePlayer\nkMsgWakePlayer = g_steeringToMovieSmallData + 272\n");
__asm__(".globl kExprReadBuf\nkExprReadBuf = g_steeringToMovieSmallData + 280\n");
__asm__(".globl kExprMpeg\nkExprMpeg = g_steeringToMovieSmallData + 288\n");
__asm__(".globl kMsgYieldEnter\nkMsgYieldEnter = g_steeringToMovieSmallData + 296\n");
__asm__(".globl kMsgYieldExit\nkMsgYieldExit = g_steeringToMovieSmallData + 304\n");
__asm__(".globl kMsgDemuxEnter\nkMsgDemuxEnter = g_steeringToMovieSmallData + 312\n");
__asm__(".globl kMsgDemuxExit\nkMsgDemuxExit = g_steeringToMovieSmallData + 320\n");
__asm__(".globl kMsgEnd1\nkMsgEnd1 = g_steeringToMovieSmallData + 328\n");
__asm__(".globl kMsgEnd2\nkMsgEnd2 = g_steeringToMovieSmallData + 336\n");
__asm__(".globl kMsgEnd3\nkMsgEnd3 = g_steeringToMovieSmallData + 344\n");
__asm__(".globl kMsgEnd4\nkMsgEnd4 = g_steeringToMovieSmallData + 352\n");
__asm__(".globl g_movieForeground\ng_movieForeground = g_steeringToMovieSmallData + 360\n");
__asm__(".globl __defaultTh\n__defaultTh = g_steeringToMovieSmallData + 364\n");
__asm__(".globl g_videoDecThread\ng_videoDecThread = g_steeringToMovieSmallData + 368\n");
__asm__(".globl g_movieThreadPriority\ng_movieThreadPriority = g_steeringToMovieSmallData + 372\n");
__asm__(".globl g_movieDisplayVerbosity\ng_movieDisplayVerbosity = g_steeringToMovieSmallData + 376\n");
__asm__(".globl g_activeMovieDisplay\ng_activeMovieDisplay = g_steeringToMovieSmallData + 380\n");
__asm__(".globl g_movieTextureStarted\ng_movieTextureStarted = g_steeringToMovieSmallData + 384\n");
__asm__(".globl g_audioDecVerbosity\ng_audioDecVerbosity = g_steeringToMovieSmallData + 388\n");
__asm__(".globl g_videoDecVerbosity\ng_videoDecVerbosity = g_steeringToMovieSmallData + 392\n");
__asm__(".globl kMpegSequenceEndCode\nkMpegSequenceEndCode = g_steeringToMovieSmallData + 400\n");
__asm__(".globl kFmtThreadCurrent\nkFmtThreadCurrent = g_steeringToMovieSmallData + 408\n");
__asm__(".globl kFmtThreadOther\nkFmtThreadOther = g_steeringToMovieSmallData + 416\n");
__asm__(".globl kMsgMpegProgressDot\nkMsgMpegProgressDot = g_steeringToMovieSmallData + 424\n");
