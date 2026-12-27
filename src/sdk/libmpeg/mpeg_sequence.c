/* MPEG sequence-header parsing, decoder error reporting, and reference-image initialization. */
#include "c_library.h"
#include "mpeg_decode.h"

static unsigned long gMpegReferenceDmaTagBuffer[64] __attribute__((aligned(64)));
static unsigned long gMpegInputDmaTags[304] __attribute__((aligned(64)));

/* Prints an MPEG decoder error message to the fallback console. */
void _ErrMessage(const char *message)
{
    printf("[MPEG ERROR]%s\n", message);
}

/* Formats a numeric MPEG decoder error and dispatches it through the common error path. */
void _Error1(const char *format, unsigned int code)
{
    char message[256];

    sprintf(message, format, code);
    _Error(message);
}

/* Dispatches an MPEG decoder error callback or prints the message to the fallback console. */
void _Error(const char *message)
{
    sceMpeg *mp = gMpegActiveDecoder;
    sceMpegCbDataError event;

    if (mp && mp->sys &&
        ((MpegDecoder *)mp->sys)->handlers[sceMpegCbError].callback) {
        event.type = sceMpegCbError;
        event.errMessage = (char *)message;
        _dispatchMpegCallback(mp, (sceMpegCbData *)&event);
    } else
        _ErrMessage(message);
}

/* Sends the data with a chain of tags, since one tag takes less than 65,536 quadwords. */
void _sendDataToIPU(unsigned char *data, int size)
{
    unsigned long *tag = (unsigned long *)EE_UNCACHED(gMpegInputDmaTags);

    while (size > 0) {
        int bytes = size > 0xfff40 ? 0xfff40 : size;
        int id;
        unsigned int addr, qwc;

        addr = EE_PHYSICAL(data);
        size -= bytes;
        id = size ? 3 : 0;
        qwc = (bytes + 15) / 16;
        /* REF for intermediate spans, REFE for the last one. */
        *tag = ((unsigned long)addr << 32) |
               ((unsigned long)id << 28) | qwc;
        data += bytes;
        tag += 2;
    }
    DPUT_D4_TADR(EE_PHYSICAL(gMpegInputDmaTags));
    DPUT_D4_QWC(0);
    DPUT_D4_CHCR(EE_DMA_START | EE_DMA_CHAIN | EE_DMA_FROM_MEMORY);
}

/* Initializes a reference-image geometry record and clears its readiness flag. */
int _RefImageInit(MpegRefImage *picture, int width, int height)
{
    picture->width = width;
    picture->height = height;
    picture->mbWidth = width >> 4;
    picture->mbHeight = height >> 4;
    picture->ready = 0;
    return 1;
}

/* Parses the MPEG sequence header and configures the quantization matrices. */
void _sequenceHeader(void)
{
    unsigned int header = _nextBit(32);
    gMpegFrameRateCode = header & 15;
    gMpegAspectRatioCode = (header >> 4) & 15;
    gMpegVerticalSize = (header >> 8) & 0xfff;
    gMpegHorizontalSize = header >> 20;
    if (gMpegVerticalSize > 2800)
        _Error("vertical size > 2800");

    header = _nextBit(30);
    gMpegConstrainedParameters = header & 1;
    gMpegVbvBufferSize = (header >> 1) & 0x3ff;
    gMpegBitRateValue = header >> 12;
    gMpegLoadIntraMatrix = _nextBit(1);
    if (gMpegLoadIntraMatrix) {
        _waitIpuIdle();
        _sendIpuCommand(EE_IPU_SETIQ);
        _waitIpuIdle();
    } else
        _setDefaultQM(EE_IPU_SETIQ, gMpegDefaultIntraMatrix);
    gMpegLoadNonIntraMatrix = _nextBit(1);
    if (gMpegLoadNonIntraMatrix) {
        _waitIpuIdle();
        _sendIpuCommand(EE_IPU_SETNIQ);
        _waitIpuIdle();
    } else
        _setDefaultQM(EE_IPU_SETNIQ, gMpegDefaultNonIntraMatrix);
    _extensionAndUserData();
}

/* Loads a default quantization matrix through the IPU while pausing decoder DMA. */
void _setDefaultQM(unsigned int command, const unsigned char *matrix)
{
    sceMpegCbData event;

    event.type = sceMpegCbStopDMA;
    _dispatchMpegCallback(gMpegActiveDecoder, &event);
    _waitIpuIdle();
    *IPU_CMD = EE_IPU_BCLR;
    _waitIpuIdle();
    *D4_MADR = EE_PHYSICAL(matrix);
    *D4_QWC = 4;
    *D4_CHCR = EE_DMA_START | EE_DMA_FROM_MEMORY;
    _sendIpuCommand(command);
    _waitIpuIdle();
    event.type = sceMpegCbRestartDMA;
    _dispatchMpegCallback(gMpegActiveDecoder, &event);
}

/* Parses MPEG-2 sequence extensions and expands the coded dimensions and rates. */
void _sequenceExtension(void)
{
    unsigned int header;
    int rateExt, heightExt, widthExt, bufferExt;

    gMpegIsMpeg2 = 1;
    _ipuSetMPEG1(0);
    header = _nextBit(28);
    rateExt = (header >> 1) & 0xfff;
    heightExt = (header >> 13) & 3;
    widthExt = (header >> 15) & 3;
    gMpegChromaFormat = (header >> 17) & 3;
    if (gMpegChromaFormat != 1)
        _Error("_chroma_format needs to be 1: 420");
    gMpegProgressiveSequence = (header >> 19) & 1;
    gMpegProfileAndLevel = header >> 20;
    header = _nextBit(16);
    gMpegFrameRateExtensionD = header & 31;
    gMpegFrameRateExtensionN = (header >> 5) & 3;
    gMpegLowDelay = (header >> 7) & 1;
    bufferExt = header >> 8;
    if (gMpegProfileAndLevel != 0x48 && gMpegProfileAndLevel != 0x58)
        _Error("Unsupported profile/level");
    gMpegHorizontalSize = (widthExt << 12) | (gMpegHorizontalSize & 0xfff);
    gMpegVerticalSize = (heightExt << 12) | (gMpegVerticalSize & 0xfff);
    gMpegBitRateValue += rateExt << 18;
    gMpegVbvBufferSize += bufferExt << 10;
}

/* Parses the sequence display color description and display dimensions. */
void _sequenceDisplayExtension(void)
{
    gMpegVideoFormat = _nextBit(3);
    gMpegColorDescription = _nextBit(1);
    if (gMpegColorDescription) {
        gMpegColorPrimaries = _nextBit(8);
        gMpegTransferCharacteristics = _nextBit(8);
        gMpegMatrixCoefficients = _nextBit(8);
    }
    gMpegDisplayWidth = _nextBit(14);
    _nextBit(1); /* marker bit */
    gMpegDisplayHeight = _nextBit(14);
}

/* Reports that scalable sequence extensions are unsupported. */
void _sequenceScalableExtension(void)
{
    _Error("_sequenceScalableExtension() is not implemented");
}

/* Reports an extension identifier that the decoder does not recognize. */
void _unrecognizedExtension(void)
{
    _Error("Unknown Extension");
}

/* Reports that spatially scalable picture extensions are unsupported. */
void _pictureSpatialScalableExtension(void)
{
    _Error("_pictureSpatialScalableExtension is not supported");
}

/* Reports that temporally scalable picture extensions are unsupported. */
void _pictureTemporalScalableExtension(void)
{
    _Error("_pictureTemporalScalableExtension is not supported");
}

/* Derives decoder geometry, allocates frame buffers, and assigns reference-picture roles. */
void _initSeq(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;
    unsigned int size, rowBytes;

    if (!gMpegIsMpeg2) {
        gMpegPictureStructure = MPEG_FRAME_PICTURE;
        gMpegProgressiveSequence = 1;
        gMpegChromaFormat = 1;
        gMpegProgressiveFrame = 1;
        gMpegFramePredFrameDct = 1;
        gMpegMatrixCoefficients = 5;
    }
    gMpegMbWidth = (gMpegHorizontalSize + 15) / 16;
    gMpegMbHeight = gMpegIsMpeg2 && !gMpegProgressiveSequence ?
        2 * ((gMpegVerticalSize + 31) / 32) : (gMpegVerticalSize + 15) / 16;
    gMpegFrameWidth = gMpegMbWidth * 16;
    gMpegFrameHeight = gMpegMbHeight * 16;
    rowBytes = gMpegFrameHeight * MPEG_MACROBLOCK_SIZE;
    size = gMpegFrameWidth * rowBytes / (16 * 16);
    if (!state->buffers[0])
        state->buffers[0] = _alalcAlloc(&state->area, size, 64);
    if (!state->buffers[1])
        state->buffers[1] = _alalcAlloc(&state->area, size, 64);
    if (!state->buffers[2])
        state->buffers[2] = _alalcAlloc(&state->area, size, 64);
    _initRefImages(&gMpegRefImage0, &gMpegRefImage1, &gMpegRefImage2,
                   &gMpegTopRefImage0, &gMpegTopRefImage1, &gMpegTopRefImage2,
                   &gMpegBottomRefImage0, &gMpegBottomRefImage1, &gMpegBottomRefImage2,
                   state->buffers[0], state->buffers[1], state->buffers[2]);
    _RefImageInit(&gMpegRefImage0, gMpegFrameWidth, gMpegFrameHeight);
    _RefImageInit(&gMpegRefImage1, gMpegFrameWidth, gMpegFrameHeight);
    _RefImageInit(&gMpegRefImage2, gMpegFrameWidth, gMpegFrameHeight);
    _RefImageInit(&gMpegTopRefImage0, gMpegFrameWidth, gMpegFrameHeight / 2);
    _RefImageInit(&gMpegTopRefImage1, gMpegFrameWidth, gMpegFrameHeight / 2);
    _RefImageInit(&gMpegTopRefImage2, gMpegFrameWidth, gMpegFrameHeight / 2);
    _RefImageInit(&gMpegBottomRefImage0, gMpegFrameWidth, gMpegFrameHeight / 2);
    _RefImageInit(&gMpegBottomRefImage1, gMpegFrameWidth, gMpegFrameHeight / 2);
    _RefImageInit(&gMpegBottomRefImage2, gMpegFrameWidth, gMpegFrameHeight / 2);
    gMpegChromaWidth = gMpegFrameWidth >> 1;
    gMpegChromaHeight = gMpegFrameHeight >> 1;
    gMpegForwardReferencePicture = &gMpegRefImage0;
    gMpegBackwardReferencePicture = &gMpegRefImage1;
    gMpegBPicture = &gMpegRefImage2;
    gMpegFirstReferenceTopField = &gMpegTopRefImage0;
    gMpegSecondReferenceTopField = &gMpegTopRefImage1;
    gMpegBTopField = &gMpegTopRefImage2;
    gMpegFirstReferenceBottomField = &gMpegBottomRefImage0;
    gMpegSecondReferenceBottomField = &gMpegBottomRefImage1;
    gMpegBBottomField = &gMpegBottomRefImage2;
    if (gMpegPictureStructure != MPEG_FRAME_PICTURE)
        _Error("(Warnning) !! FIELD_PICTURE !!\n");
}

unsigned char gMpegDefaultIntraMatrix[64] __attribute__((aligned(64))) = {
    8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
    27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
    29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
    35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83
};
unsigned char gMpegDefaultNonIntraMatrix[64] = {
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16
};
int gMpegMotionFCodes[4] = { 0 };
int gMpegFrameCenterHorizontal[4] = { 0 };
int gMpegFrameCenterVertical[4] = { 0 };

/* Small-data decoder state of libmpeg (compiled with -G8). */
MpegScratchBuffer *gMpegScratchBuffers __attribute__((aligned(8))) = MPEG_SCRATCH_BUFFERS;
unsigned char *gMpegOutputImage = 0;
ee_u64 *gMpegReferenceDmaTags = (ee_u64 *)gMpegReferenceDmaTagBuffer;
short *gMpegPrediction = MPEG_SCRATCH_PREDICTION;
sceMpeg *gMpegActiveDecoder = 0;
unsigned char *gMpegInputData = 0;
int gMpegBitWindowStale = 1;

static volatile unsigned int *gMpegIpuCmd __attribute__((aligned(8))) = IPU_CMD;
static volatile unsigned int *gMpegIpuCtrl = IPU_CTRL;
static volatile unsigned int *gMpegIpuBp = IPU_BP;
static volatile unsigned int *gMpegIpuTop = IPU_TOP;
static volatile unsigned int *gMpegD4Tadr = D4_TADR;
static volatile unsigned int *gMpegD4Madr = D4_MADR;
static volatile unsigned int *gMpegD4Chcr = D4_CHCR;
static volatile unsigned int *gMpegD4Qwc = D4_QWC;
static volatile unsigned int *gMpegD3Madr = D3_MADR;
static volatile unsigned int *gMpegD3Chcr = D3_CHCR;
static volatile unsigned int *gMpegD3Qwc = D3_QWC;

int gMpegInputSize = 0;
int gMpegFrameCount = 0;
int gMpegFault = 0;
int gMpegFrameWidth = 0;
int gMpegFrameHeight = 0;
int gMpegChromaWidth = 0;
int gMpegChromaHeight = 0;
int gMpegSecondField = 0;

int gMpegHorizontalSize = 0;
int gMpegVerticalSize = 0;
int gMpegMbWidth = 0;
int gMpegMbHeight = 0;
int gMpegAspectRatioCode = 0;
int gMpegFrameRateCode = 0;
int gMpegBitRateValue = 0;
int gMpegVbvBufferSize = 0;
int gMpegConstrainedParameters = 0;
int gMpegProfileAndLevel = 0;
int gMpegProgressiveSequence = 0;
int gMpegChromaFormat = 0;
int gMpegLowDelay = 0;
int gMpegFrameRateExtensionN = 0;
int gMpegFrameRateExtensionD = 0;
int gMpegVideoFormat = 0;
int gMpegColorDescription = 0;
int gMpegColorPrimaries = 0;
int gMpegTransferCharacteristics = 0;
int gMpegMatrixCoefficients = 0;
int gMpegDisplayWidth = 0;
int gMpegDisplayHeight = 0;

int gMpegTemporalReference = 0;
int gMpegPictureCodingType = 0;
int gMpegVbvDelay = 0;
int gMpegFullPelForward = 0;
int gMpegForwardFCode = 0;
int gMpegFullPelBackward = 0;
int gMpegBackwardFCode = 0;
int gMpegIntraDcPrecision = 0;
int gMpegPictureStructure = 0;
int gMpegTopFieldFirst = 0;
int gMpegFramePredFrameDct = 0;
int gMpegConcealmentMotionVectors = 0;
int gMpegIntraVlcFormat = 0;
int gMpegRepeatFirstField = 0;
int gMpegChroma420Type = 0;
int gMpegProgressiveFrame = 0;
int gMpegCompositeDisplay = 0;
int gMpegVAxis = 0;
int gMpegFieldSequence = 0;
int gMpegSubCarrier = 0;
int gMpegBurstAmplitude = 0;
int gMpegSubCarrierPhase = 0;
int gMpegCopyrightFlag = 0;
int gMpegCopyrightIdentifier = 0;
int gMpegOriginalOrCopy = 0;
int gMpegCopyrightNumber1 = 0;
int gMpegCopyrightNumber2 = 0;
int gMpegCopyrightNumber3 = 0;

int gMpegDropFrameFlag = 0;
int gMpegTimeCodeHours = 0;
int gMpegTimeCodeMinutes = 0;
int gMpegTimeCodeSeconds = 0;
int gMpegTimeCodePictures = 0;
int gMpegClosedGop = 0;
int gMpegBrokenLink = 0;
int gMpegFrameNumber = 0;

int gMpegMacroblockIntra = 0;
int gMpegResetDcPredictors = 0;
int gMpegQuantizerScaleCode = 0;

MpegRefImage *gMpegForwardReferencePicture = 0;
MpegRefImage *gMpegBackwardReferencePicture = 0;
MpegRefImage *gMpegCurrentPicture = 0;
MpegRefImage *gMpegBPicture = 0;
MpegRefImage *gMpegFirstReferenceTopField = 0;
MpegRefImage *gMpegSecondReferenceTopField = 0;
MpegRefImage *gMpegCurrentTopField = 0;
MpegRefImage *gMpegBTopField = 0;
MpegRefImage *gMpegFirstReferenceBottomField = 0;
MpegRefImage *gMpegSecondReferenceBottomField = 0;
MpegRefImage *gMpegCurrentBottomField = 0;
MpegRefImage *gMpegBBottomField = 0;
int gMpegNeverRead = 0;
int gMpegPictureWritten = 0;
long gMpegPicturePts = 0;
long gMpegPictureDts = 0;

unsigned int gMpegBitWindow = 0;
int gMpegCachedBits = 0;
int gMpegLoadIntraMatrix = 0;
int gMpegLoadNonIntraMatrix = 0;
static int gMpegUnusedFlags[2] = { 0, 0 };
int gMpegIsMpeg2 = 0;
int gMpegQuantizerScaleType = 0;
int gMpegAlternateScan = 0;
static int gMpegUnusedFlag = 0;
int gMpegIntraSlice = 0;
int gMpegFrameNumberBase = 0;
int gMpegHighestFrameNumber = -1;
int gMpegTemporalReferenceReset = 0;
int gMpegTemporalReferenceWrapped = 0;
int gMpegPreviousTemporalReference = 0;
int gMpegCscHandlerError = 0;
