#include "c_library.h"
#include "mpeg_decode.h"

void _ErrMessage(const char *message)
{
    printf("[MPEG ERROR]%s\n", message);
}

void _Error1(const char *format, unsigned int code)
{
    char message[256];

    sprintf(message, format, code);
    _Error(message);
}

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

int _RefImageInit(MpegRefImage *picture, int width, int height)
{
    picture->width = width;
    picture->height = height;
    picture->mbWidth = width >> 4;
    picture->mbHeight = height >> 4;
    picture->ready = 0;
    return 1;
}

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

void _sequenceScalableExtension(void)
{
    _Error("_sequenceScalableExtension() is not implemented");
}

void _unrecognizedExtension(void)
{
    _Error("Unknown Extension");
}

void _pictureSpatialScalableExtension(void)
{
    _Error("_pictureSpatialScalableExtension is not supported");
}

void _pictureTemporalScalableExtension(void)
{
    _Error("_pictureTemporalScalableExtension is not supported");
}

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
