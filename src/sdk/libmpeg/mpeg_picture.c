/* MPEG picture-header extensions, reference-picture selection, color conversion, and bitstream helpers. */
#include <eekernel.h>
#include "mpeg_decode.h"

/* Parses picture coding flags and mirrors the IPU coding controls. */
void _pictureCodingExtension(void)
{
    volatile unsigned int *control = IPU_CTRL;

    gMpegMotionFCodes[0] = _nextBit(4);
    gMpegMotionFCodes[1] = _nextBit(4);
    gMpegMotionFCodes[2] = _nextBit(4);
    gMpegMotionFCodes[3] = _nextBit(4);

    gMpegIntraDcPrecision = _nextBit(2);
    *control = (*control & ~(3 << 16)) | (gMpegIntraDcPrecision << 16);
    gMpegPictureStructure = _nextBit(2);
    gMpegTopFieldFirst = _nextBit(1);
    gMpegFramePredFrameDct = _nextBit(1);
    gMpegConcealmentMotionVectors = _nextBit(1);
    gMpegQuantizerScaleType = _nextBit(1);
    *control = (*control & ~(1 << 22)) | (gMpegQuantizerScaleType << 22);
    gMpegIntraVlcFormat = _nextBit(1);
    *control = (*control & ~(1 << 21)) | (gMpegIntraVlcFormat << 21);
    gMpegAlternateScan = _nextBit(1);
    *control = (*control & ~(1 << 20)) | (gMpegAlternateScan << 20);
    gMpegRepeatFirstField = _nextBit(1);
    gMpegChroma420Type = _nextBit(1);
    gMpegProgressiveFrame = _nextBit(1);

    gMpegCompositeDisplay = _nextBit(1);
    if (gMpegCompositeDisplay) {
        gMpegVAxis = _nextBit(1);
        gMpegFieldSequence = _nextBit(3);
        gMpegSubCarrier = _nextBit(1);
        gMpegBurstAmplitude = _nextBit(7);
        gMpegSubCarrierPhase = _nextBit(8);
    }
}

/* Skips extra_information_picture and extra_information_slice. */
void _extrainfo(void)
{
    while (_nextBit(1))
        _flushBuf(8);
}

/* Numbers the picture in the order of display. The temporal reference counts to 1023 and starts
   again with each group of pictures. */
void _updateTempTackData(void)
{
    int reference = gMpegTemporalReference;

    if (gMpegPictureCodingType != MPEG_B_PICTURE && reference != gMpegPreviousTemporalReference) {
        if (gMpegTemporalReferenceWrapped) {
            gMpegFrameNumberBase += 1024;
            gMpegTemporalReferenceWrapped = 0;
        }
        if (reference < gMpegPreviousTemporalReference && !gMpegTemporalReferenceReset)
            gMpegTemporalReferenceWrapped = 1;
        gMpegPreviousTemporalReference = reference;
        gMpegTemporalReferenceReset = 0;
    }
    gMpegFrameNumber = gMpegFrameNumberBase + reference;
    if (gMpegTemporalReferenceWrapped && reference <= gMpegPreviousTemporalReference)
        gMpegFrameNumber += 1024;
    gMpegHighestFrameNumber = gMpegFrameNumber > gMpegHighestFrameNumber ?
        gMpegFrameNumber : gMpegHighestFrameNumber;
}

/* Parses the group-of-pictures time code and GOP status flags. */
void _groupOfPicturesHeader(void)
{
    gMpegFrameNumberBase = gMpegHighestFrameNumber + 1;
    gMpegTemporalReferenceReset = 1;

    gMpegDropFrameFlag = _nextBit(1);
    gMpegTimeCodeHours = _nextBit(5);
    gMpegTimeCodeMinutes = _nextBit(6);
    _nextBit(1); /* marker bit */
    gMpegTimeCodeSeconds = _nextBit(6);
    gMpegTimeCodePictures = _nextBit(6);
    gMpegClosedGop = _nextBit(1);
    gMpegBrokenLink = _nextBit(1);
    _extensionAndUserData();
}

/* Parses quantization-matrix extension flags and requests IPU matrix loads. */
void _quantMatrixExtension(void)
{
    gMpegLoadIntraMatrix = _nextBit(1);
    if (gMpegLoadIntraMatrix) {
        _waitIpuIdle();
        _sendIpuCommand(EE_IPU_SETIQ);
        _waitIpuIdle();
    }
    gMpegLoadNonIntraMatrix = _nextBit(1);
    if (gMpegLoadNonIntraMatrix) {
        _waitIpuIdle();
        _sendIpuCommand(EE_IPU_SETNIQ);
        _waitIpuIdle();
    }
    if (_nextBit(1))
        _Error("load_chroma_intra_quantizer_matrix == 1\n");
    if (_nextBit(1))
        _Error("load_chroma_non_intra_quantizer_matrix == 1\n");
}

/* Parses the display offsets for each field or frame presentation. */
void _pictureDisplayExtension(void)
{
    int count, i;

    /* One offset for each field or frame that the picture is shown as. */
    if (gMpegProgressiveSequence) {
        if (gMpegRepeatFirstField)
            count = gMpegTopFieldFirst ? 3 : 2;
        else
            count = 1;
    } else {
        if (gMpegPictureStructure != MPEG_FRAME_PICTURE)
            count = 1;
        else
            count = gMpegRepeatFirstField ? 3 : 2;
    }
    for (i = 0; i < count; ++i) {
        gMpegFrameCenterHorizontal[i] = _nextBit(16);
        _nextBit(1); /* marker bit */
        gMpegFrameCenterVertical[i] = _nextBit(16);
        _nextBit(1); /* marker bit */
    }
}

/* Parses the MPEG copyright identifier and registration numbers. */
void _copyrightExtension(void)
{
    gMpegCopyrightFlag = _nextBit(1);
    gMpegCopyrightIdentifier = _nextBit(8);
    gMpegOriginalOrCopy = _nextBit(1);
    _nextBit(7); /* reserved */
    _nextBit(1); /* marker bit */
    gMpegCopyrightNumber1 = _nextBit(20);
    _nextBit(1); /* marker bit */
    gMpegCopyrightNumber2 = _nextBit(22);
    _nextBit(1); /* marker bit */
    gMpegCopyrightNumber3 = _nextBit(22);
}

/* Selects the current frame or field buffer and decodes its picture data. */
int _decPicture(int frame, int refCount)
{
    MpegRefImage *picture;
    int result;

    if (gMpegPictureStructure == MPEG_FRAME_PICTURE && gMpegSecondField) {
        _Error("odd number of field pictures\n");
        gMpegSecondField = 0;
    }
    switch (gMpegPictureStructure) {
    case MPEG_FRAME_PICTURE:
        picture = gMpegCurrentPicture;
        break;
    case MPEG_TOP_FIELD:
        picture = gMpegCurrentTopField;
        break;
    case MPEG_BOTTOM_FIELD:
        picture = gMpegCurrentBottomField;
        break;
    default:
        picture = gMpegCurrentPicture;
        _Error("unknown picture sutructure\n");
        break;
    }

    result = _pictureData0(frame);
    if (result)
        picture->ready = 1;
    return result;
}

/* Writes the picture that is next in the order of display: a B picture at once, any other
   when the following one has been decoded. */
void _outputFrame(int frame, int enabled)
{
    if (enabled && (gMpegPictureStructure == MPEG_FRAME_PICTURE || gMpegSecondField)) {
        if (gMpegPictureStructure == MPEG_FRAME_PICTURE) {
            MpegRefImage *picture = gMpegPictureCodingType == MPEG_B_PICTURE ?
                gMpegBPicture : gMpegForwardReferencePicture;

            _dispRefImage(picture, frame - 1);
        } else {
            MpegRefImage *top, *bottom;

            if (gMpegPictureCodingType == MPEG_B_PICTURE) {
                top = gMpegBTopField;
                bottom = gMpegBBottomField;
            } else {
                top = gMpegFirstReferenceTopField;
                bottom = gMpegFirstReferenceBottomField;
            }
            _dispRefImageField(top, bottom, frame - 1);
        }
    }
}

/* Chooses the buffer for a new picture and notes what its headers say. Returns 0 when a picture
   that it refers to is missing. */
int _updateRefImage(void)
{
    MpegRefImage *picture = 0, *swapped;
    MpegDecoder *decoder = gMpegActiveDecoder->sys;
    int valid = 0;
    int limit = gMpegPictureStructure == MPEG_FRAME_PICTURE ? 2 : 4;

    if (decoder->pictureCounts[0] + decoder->pictureCounts[1] >= limit)
        gMpegClosedGop = 0;

    if (gMpegPictureCodingType == MPEG_B_PICTURE) {
        gMpegCurrentPicture = gMpegBPicture;
        gMpegCurrentTopField = gMpegBTopField;
        gMpegCurrentBottomField = gMpegBBottomField;
        if (gMpegBrokenLink) {
            gMpegForwardReferencePicture->ready = 0;
            gMpegFirstReferenceTopField->ready = 0;
            gMpegFirstReferenceBottomField->ready = 0;
            gMpegBrokenLink = 0;
        }
        if (gMpegPictureStructure == MPEG_FRAME_PICTURE) {
            if (gMpegForwardReferencePicture->ready == 1 || gMpegClosedGop) {
                if (gMpegBackwardReferencePicture->ready == 1)
                    valid = 1;
            }
        } else {
            if ((gMpegFirstReferenceTopField->ready == 1 &&
                 gMpegFirstReferenceBottomField->ready == 1) || gMpegClosedGop) {
                if (gMpegSecondReferenceTopField->ready == 1 &&
                    gMpegSecondReferenceBottomField->ready == 1)
                    valid = 1;
            }
        }
    } else {
        if (!gMpegSecondField) {
            swapped = gMpegForwardReferencePicture;
            gMpegForwardReferencePicture = gMpegBackwardReferencePicture;
            gMpegBackwardReferencePicture = swapped;
            swapped = gMpegFirstReferenceTopField;
            gMpegFirstReferenceTopField = gMpegSecondReferenceTopField;
            gMpegSecondReferenceTopField = swapped;
            swapped = gMpegFirstReferenceBottomField;
            gMpegFirstReferenceBottomField = gMpegSecondReferenceBottomField;
            gMpegSecondReferenceBottomField = swapped;
        }
        gMpegCurrentPicture = gMpegBackwardReferencePicture;
        gMpegCurrentTopField = gMpegSecondReferenceTopField;
        gMpegCurrentBottomField = gMpegSecondReferenceBottomField;
        if (gMpegPictureStructure == MPEG_FRAME_PICTURE) {
            if (gMpegPictureCodingType != MPEG_P_PICTURE ||
                gMpegForwardReferencePicture->ready == 1)
                valid = 1;
        } else {
            if (gMpegPictureCodingType != MPEG_P_PICTURE || gMpegSecondField ||
                (gMpegFirstReferenceTopField->ready == 1 &&
                 gMpegFirstReferenceBottomField->ready == 1))
                valid = 1;
        }
    }
    switch (gMpegPictureStructure) {
    case MPEG_FRAME_PICTURE:
        picture = gMpegCurrentPicture;
        break;
    case MPEG_TOP_FIELD:
        picture = gMpegCurrentTopField;
        break;
    case MPEG_BOTTOM_FIELD:
        picture = gMpegCurrentBottomField;
        break;
    }
    picture->ready = 0;
    picture->codingType = gMpegPictureCodingType;
    picture->structure = gMpegPictureStructure;
    picture->progressiveSequence = gMpegProgressiveSequence;
    picture->progressiveFrame = gMpegProgressiveFrame;
    picture->topFieldFirst = gMpegTopFieldFirst;
    picture->repeatFirstField = gMpegRepeatFirstField;
    picture->centerHorizontal[0] = gMpegFrameCenterHorizontal[0];
    picture->centerHorizontal[1] = gMpegFrameCenterHorizontal[1];
    picture->centerHorizontal[2] = gMpegFrameCenterHorizontal[2];
    picture->centerVertical[0] = gMpegFrameCenterVertical[0];
    picture->centerVertical[1] = gMpegFrameCenterVertical[1];
    picture->centerVertical[2] = gMpegFrameCenterVertical[2];
    picture->pts = gMpegPicturePts;
    picture->dts = gMpegPictureDts;
    picture->displayWidth = gMpegDisplayWidth;
    picture->displayHeight = gMpegDisplayHeight;
    return valid;
}

/* Copies a reference image through the scratchpad in macroblock-sized storage. */
void _cpr8(MpegRefImage *picture)
{
    _copyThroughSpr((unsigned char *)EE_UNCACHED(gMpegOutputImage),
                    (const unsigned char *)EE_UNCACHED(picture->data),
                    picture->mbWidth * picture->mbHeight * MPEG_MACROBLOCK_SIZE);
}

/* Copies through the scratchpad, at most 14 of its 16 KB at a time. */
int _copyThroughSpr(unsigned char *destination, const unsigned char *src, int size)
{
    int remaining = size;

    while (remaining > 0) {
        int chunk = remaining > 0x3800 ? 0x3800 : remaining;
        unsigned int address;

        *D9_SADR = 0;
        address = EE_PHYSICAL(src);
        *D9_MADR = address;
        *D9_QWC = chunk >> 4;
        *D9_CHCR = EE_DMA_START | EE_DMA_FROM_MEMORY;
        while (*D9_CHCR & EE_DMA_START)
            ;

        *D8_SADR = 0;
        *D8_MADR = EE_PHYSICAL(destination);
        *D8_QWC = chunk >> 4;
        *D8_CHCR = EE_DMA_START;
        while (*D8_CHCR & EE_DMA_START)
            ;
        while (*D8_QWC)
            ;
        remaining -= chunk;
        src += chunk;
        destination += chunk;
    }
    return size;
}

/* Converts the picture that the IPU is given to RGB. */
void _doCSC(unsigned char *output, int count)
{
    sceMpegCbData event;
    int qwc = count * (MPEG_RGB_SIZE / 16);

    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *D3_MADR = EE_PHYSICAL(output);
    *D3_QWC = qwc;
    *D3_CHCR = EE_DMA_START;
    _sendIpuCommand(EE_IPU_CSC | count);
    event.type = sceMpegCbBackground;
    _dispatchMpegCallback(gMpegActiveDecoder, &event);
    while ((*D3_CHCR >> 8) & 1)
        ;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
}

/* The most macroblocks that the IPU converts for one command. */
#define CSC_LIMIT   1023

/* A larger picture takes two commands, the second one for as many as possible. The handler gives
   it when the first is done, and notes the end of the second. */
int _ch3dmaCSC(int channel)
{
    if (*D3_QWC || (*D3_CHCR & EE_DMA_START)) {
        gMpegCscHandlerError = 1;
        return 0;
    }
    if (!gMpegCscTransfer.phase) {
        *D3_MADR = gMpegCscTransfer.address;
        *D3_QWC = gMpegCscTransfer.qwc;
        *D3_CHCR = EE_DMA_START;
        *IPU_CMD = gMpegCscTransfer.blocks | EE_IPU_CSC;
    }
    ++gMpegCscTransfer.phase;
    return 0;
}

/* Runs a large color-space conversion as two DMA commands with a channel handler. */
void _doCSC2(unsigned char *output, int count)
{
    sceMpegCbData event;
    int handler;
    int first = count - CSC_LIMIT;
    unsigned int address = EE_PHYSICAL((unsigned int)output + first * MPEG_RGB_SIZE);
    int firstQwc = first * (MPEG_RGB_SIZE / 16);

    gMpegCscTransfer.phase = 0;
    gMpegCscTransfer.address = address;
    gMpegCscTransfer.qwc = CSC_LIMIT * (MPEG_RGB_SIZE / 16);
    gMpegCscTransfer.blocks = CSC_LIMIT;
    gMpegCscHandlerError = 0;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    handler = AddDmacHandler(EE_DMA_CHANNEL_FROM_IPU, _ch3dmaCSC, 0);
    *D_STAT = 1 << EE_DMA_CHANNEL_FROM_IPU;
    EnableDmac(EE_DMA_CHANNEL_FROM_IPU);
    *D3_MADR = EE_PHYSICAL(output);
    *D3_QWC = firstQwc;
    *D3_CHCR = EE_DMA_START;
    *IPU_CMD = EE_IPU_CSC | first;
    event.type = sceMpegCbBackground;
    _dispatchMpegCallback(gMpegActiveDecoder, &event);
    while (gMpegCscTransfer.phase < 2)
        ;
    if (gMpegCscHandlerError)
        _Error("CSC handler error\n");
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    DisableDmac(EE_DMA_CHANNEL_FROM_IPU);
    RemoveDmacHandler(EE_DMA_CHANNEL_FROM_IPU, handler);
}

/* Copies a decoded reference image to the IPU and converts it to the output format. */
void _csc_storeRefImage(MpegRefImage *picture)
{
    sceMpegCbData event;
    sceMpeg *mpeg = gMpegActiveDecoder;
    int count = picture->mbWidth * picture->mbHeight;

    event.type = sceMpegCbStopDMA;
    _dispatchMpegCallback(mpeg, &event);
    if (*IPU_CTRL & IPU_CTRL_ECD_M)
        *IPU_CTRL = IPU_CTRL_RST_M;
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    _sendIpuCommand(EE_IPU_BCLR);
    while (*EE_IPU_CTRL_S32 < 0)
        ;
    *D4_MADR = EE_PHYSICAL(picture->data);
    *D4_QWC = count * (MPEG_MACROBLOCK_SIZE / 16);
    *D4_CHCR = EE_DMA_START | EE_DMA_FROM_MEMORY;
    if (count <= CSC_LIMIT)
        _doCSC(gMpegOutputImage, count);
    else
        _doCSC2(gMpegOutputImage, count);
    event.type = sceMpegCbRestartDMA;
    _dispatchMpegCallback(gMpegActiveDecoder, &event);
}

/* Initializes a circular system bitstream view and preloads its 64-bit window. */
void _sysbitInit(MpegBitStream *stream, const unsigned char *start,
                 const unsigned char *base, int size)
{
    stream->next = stream->start = start;
    stream->window = 0;
    stream->available = 0;
    stream->position = 0;
    stream->base = base;
    stream->end = base + size;
    stream->size = size;
    _sysbitFlush(stream, 0);
}

/* Peeks at the next requested bits in a system bitstream without advancing it. */
int _sysbitNext(MpegBitStream *stream, int count)
{
    return stream->window >> (64 - count);
}

/* Advances the system bitstream window and refills it from the circular input. */
void _sysbitFlush(MpegBitStream *stream, int count)
{
    stream->window <<= count;
    stream->available -= count;
    while (stream->available <= 56) {
        stream->window |= (ee_u64)*stream->next++ << (56 - stream->available);
        if (stream->next >= stream->end)
            stream->next = stream->base;
        stream->available += 8;
    }
    stream->position += count;
}

/* Reads and consumes a requested number of bits from a system bitstream. */
unsigned int _sysbitGet(MpegBitStream *stream, int count)
{
    int value = _sysbitNext(stream, count);

    _sysbitFlush(stream, count);
    return value;
}

/* Reads and consumes a single marker bit from a system bitstream. */
int _sysbitMarker(MpegBitStream *stream)
{
    int bit = _sysbitNext(stream, 1);
    _sysbitFlush(stream, 1);
    return bit;
}

/* Moves the system bitstream cursor by whole bytes and refills the window. */
void _sysbitJump(MpegBitStream *stream, int bytes)
{
    stream->window = 0;
    stream->available = 0;
    stream->position += bytes * 8;
    stream->next = stream->start + (int)(stream->position >> 3);
    if (stream->next >= stream->end)
        stream->next -= stream->size;
    _sysbitFlush(stream, 0);
}

/* Returns a circular-input pointer at a bitstream byte offset. */
const unsigned char *_sysbitPtr(MpegBitStream *stream, int offset)
{
    const unsigned char *p = stream->start + (offset >> 3);

    if (p >= stream->end)
        p -= stream->size;
    return p;
}

MpegCscTransfer gMpegCscTransfer __attribute__((aligned(8))) = { 0 };
