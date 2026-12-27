#include "mpeg_decode.h"

#define IPU_IS_BUSY ((*IPU_CTRL & (EE_IPU_BUSY | IPU_CTRL_ECD_M)) == EE_IPU_BUSY)

/* The code tables of the VDEC command. */
enum { VLC_ADDRESS_INCREMENT, VLC_MACROBLOCK_TYPE, VLC_MOTION_CODE, VLC_DUAL_PRIME_VECTOR };

/* Special codes returned by VLC_ADDRESS_INCREMENT. */
enum {
    MPEG_MB_ADDR_INVALID = 0,
    MPEG_MB_ADDR_STUFFING = 34,
    MPEG_MB_ADDR_ESCAPE = 35
};

/* Waits for the IPU, and calls the callback for missing data now and then. */
static __inline__ void waitWhileBusy(void)
{
    int count = 0;

    while (IPU_IS_BUSY) {
        if (count++ > 5000) {
            _dispatchMpegCbNodata(gMpegActiveDecoder);
            count = 0;
        }
    }
}

static __inline__ void sendCommand(unsigned int command)
{
    *IPU_CMD = command;
    gMpegBitWindowStale = gMpegCommandMovesStream[command >> 28];
}

void _ipuSetMPEG1(unsigned int enabled)
{
    *IPU_CTRL = (*IPU_CTRL & ~(1 << 23)) | (enabled << 23);
}

/* Waits for the samples of a macroblock, and reads the bits after it. */
int _waitBdecOut(void)
{
    sceMpegCbData request;
    int success = 1;
    long top;
    unsigned int bp;
    volatile unsigned int *bpReg;

    _waitIpuIdle();
    while (*D3_QWC &&
           !(*IPU_CTRL & IPU_CTRL_ECD_M)) {
        if (!*D4_QWC &&
            !(*D4_CHCR & EE_DMA_START)) {
            request.type = sceMpegCbNodata;
            _dispatchMpegCallback(gMpegActiveDecoder, &request);
        }
    }

    bpReg = IPU_BP;
    /* The SDK names the low word; the doubleword includes IPU_TOP.BUSY. */
    top = *(long *)IPU_TOP;
    bp = *bpReg;
    gMpegBitWindow = (unsigned int)top;
    if (top < 0)
        gMpegCachedBits = (bp & 31) ? 32 - (bp & 31) : 0;
    else
        gMpegCachedBits = 32;

    if (*IPU_CTRL & IPU_CTRL_ECD_M) {
        sceMpegCbData event;

        _Error("Error code detected(BDEC)");
        event.type = sceMpegCbStopDMA;
        _dispatchMpegCallback(gMpegActiveDecoder, &event);
        *IPU_CTRL = IPU_CTRL_RST_M;
        event.type = sceMpegCbRestartDMA;
        _dispatchMpegCallback(gMpegActiveDecoder, &event);
        *D3_CHCR = 0;
        *D3_QWC = 0;
        success = 0;
    }
    return success;
}

#define SECOND_REFERENCE_FIELD(bottom) \
    ((bottom) ? gMpegSecondReferenceBottomField : gMpegSecondReferenceTopField)

/* Adds the references that the motion type asks for, forward and backward. */
void _getAllRefs(int x, int y, int mbType, int motionType, int pmv[2][2][2],
                 int fieldSelect[2][2], int *dmvector)
{
    int derived[2][2];
    int field = 1;
    int average = 0;

    MPEG_CURRENT_BLOCK.count = 0;
    /* A macroblock of a P picture without a vector does not move. */
    if ((mbType & MPEG_MB_FORWARD) || gMpegPictureCodingType == MPEG_P_PICTURE) {
        if (gMpegPictureStructure == MPEG_FRAME_PICTURE) {
            if (motionType == MPEG_MOTION_FRAME || !(mbType & MPEG_MB_FORWARD)) {
                _getRef0(gMpegForwardReferencePicture, 0, 0, 0, 16, x, y,
                         pmv[0][0][0], pmv[0][0][1], 0, 0);
            } else if (motionType == MPEG_MOTION_FIELD) {
                _getRef0(gMpegForwardReferencePicture, fieldSelect[0][0], 0, 0, 8, x, y,
                         pmv[0][0][0], pmv[0][0][1] >> 1, field, 0);
                _getRef0(gMpegForwardReferencePicture, fieldSelect[1][0], 1, 0, 8, x, y,
                         pmv[1][0][0], pmv[1][0][1] >> 1, field, 0);
            } else if (motionType == MPEG_MOTION_DUAL_PRIME) {
                _dualPrimeVector(derived, dmvector, pmv[0][0][0], pmv[0][0][1] >> 1);
                _getRef0(gMpegForwardReferencePicture, 0, 0, 0, 8, x, y >> 1,
                         pmv[0][0][0], pmv[0][0][1] >> 1, field, 0);
                _getRef0(gMpegForwardReferencePicture, 1, 0, 0, 8, x, y >> 1,
                         derived[0][0], derived[0][1], field, 1);
                _getRef0(gMpegForwardReferencePicture, 1, 1, 0, 8, x, y >> 1,
                         pmv[0][0][0], pmv[0][0][1] >> 1, field, 0);
                _getRef0(gMpegForwardReferencePicture, 0, 1, 0, 8, x, y >> 1,
                         derived[1][0], derived[1][1], field, 1);
            } else
                _Error1("(a) invalid motion_type(%d)-0\n", motionType);
        } else {
            MpegRefImage *refs[2][2];
            int parity = gMpegPictureStructure == MPEG_BOTTOM_FIELD;
            int ref;

            field = 0;
            refs[0][0] = gMpegFirstReferenceTopField;
            refs[0][1] = gMpegFirstReferenceBottomField;
            refs[1][0] = gMpegSecondReferenceTopField;
            refs[1][1] = gMpegSecondReferenceBottomField;
            /* The second field of a P frame may refer to the first one. */
            if (gMpegPictureCodingType == MPEG_P_PICTURE && gMpegSecondField &&
                parity != fieldSelect[0][0])
                ref = 1;
            else
                ref = 0;
            if (motionType == MPEG_MOTION_FIELD || !(mbType & MPEG_MB_FORWARD)) {
                _getRef0(refs[ref][fieldSelect[0][0]], 0, 0, 0, 16, x, y,
                         pmv[0][0][0], pmv[0][0][1], field, 0);
            } else if (motionType == MPEG_MOTION_HALVES) {
                _getRef0(refs[ref][fieldSelect[0][0]], 0, 0, 0, 8, x, y,
                         pmv[0][0][0], pmv[0][0][1], field, 0);
                ref = 0;
                if (gMpegPictureCodingType == MPEG_P_PICTURE && gMpegSecondField &&
                    parity != fieldSelect[1][0])
                    ref = 1;
                _getRef0(refs[ref][fieldSelect[1][0]], 0, 0, 8, 8, x, y,
                         pmv[1][0][0], pmv[1][0][1], field, 0);
            } else if (motionType == MPEG_MOTION_DUAL_PRIME) {
                if (gMpegSecondField)
                    ref = 1;
                else
                    ref = 0;
                _dualPrimeVector(derived, dmvector, pmv[0][0][0], pmv[0][0][1]);
                _getRef0(refs[0][parity], 0, 0, 0, 16, x, y,
                         pmv[0][0][0], pmv[0][0][1], field, 0);
                _getRef0(refs[ref][!parity], 0, 0, 0, 16, x, y,
                         derived[0][0], derived[0][1], field, 1);
            } else
                _Error1("(b) invalid motion_type(%d)-1\n", motionType);
        }
        average = 1;
    }
    if (mbType & MPEG_MB_BACKWARD) {
        if (gMpegPictureStructure == MPEG_FRAME_PICTURE) {
            field = 1;
            if (motionType == MPEG_MOTION_FRAME) {
                _getRef0(gMpegBackwardReferencePicture, 0, 0, 0, 16, x, y,
                         pmv[0][1][0], pmv[0][1][1], 0, average);
            } else {
                _getRef0(gMpegBackwardReferencePicture, fieldSelect[0][1], 0, 0, 8, x, y,
                         pmv[0][1][0], pmv[0][1][1] >> 1, field, average);
                _getRef0(gMpegBackwardReferencePicture, fieldSelect[1][1], 1, 0, 8, x, y,
                         pmv[1][1][0], pmv[1][1][1] >> 1, field, average);
            }
        } else {
            field = 0;
            if (motionType == MPEG_MOTION_FIELD) {
                _getRef0(SECOND_REFERENCE_FIELD(fieldSelect[0][1]), 0, 0, 0, 16, x, y,
                         pmv[0][1][0], pmv[0][1][1], field, average);
            } else if (motionType == MPEG_MOTION_HALVES) {
                _getRef0(SECOND_REFERENCE_FIELD(fieldSelect[0][1]), 0, 0, 0, 8, x, y,
                         pmv[0][1][0], pmv[0][1][1], field, average);
                _getRef0(SECOND_REFERENCE_FIELD(fieldSelect[1][1]), 0, 0, 8, 8, x, y,
                         pmv[1][1][0], pmv[1][1][1], field, average);
            } else
                _Error1("(c) invalid motion_type(%d)-2\n", motionType);
        }
    }
}

int _mbType(void)
{
    int code;

    *IPU_CTRL =
        (*IPU_CTRL & ~0x07000000) | (gMpegPictureCodingType << 24);
    code = _ipuVdec(VLC_MACROBLOCK_TYPE);
    if (!code) {
        _Error1("Invalid macroblock_type code(%d)", code);
        gMpegFault = 1;
        return 0;
    }
    return code;
}

int _dmVector(void)
{
    return _ipuVdec(VLC_DUAL_PRIME_VECTOR);
}

/* Computes top/bottom dual-prime motion vectors for the alternate interlaced field. */
void _dualPrimeVector(int mv[2][2], int *delta, int x, int y)
{
    if (gMpegPictureStructure == MPEG_FRAME_PICTURE) {
        if (gMpegTopFieldFirst) {
            mv[0][0] = (x > 0 ? (x + 1) >> 1 : x >> 1) + delta[0];
            mv[0][1] = (y > 0 ? (y + 1) >> 1 : y >> 1) + delta[1] - 1;
            mv[1][0] = ((3 * x + (x > 0)) >> 1) + delta[0];
            mv[1][1] = ((3 * y + (y > 0)) >> 1) + delta[1] + 1;
        } else {
            mv[0][0] = ((3 * x + (x > 0)) >> 1) + delta[0];
            mv[0][1] = ((3 * y + (y > 0)) >> 1) + delta[1] - 1;
            mv[1][0] = (x > 0 ? (x + 1) >> 1 : x >> 1) + delta[0];
            mv[1][1] = (y > 0 ? (y + 1) >> 1 : y >> 1) + delta[1] + 1;
        }
    } else {
        mv[0][0] = (x > 0 ? (x + 1) >> 1 : x >> 1) + delta[0];
        mv[0][1] = (y > 0 ? (y + 1) >> 1 : y >> 1) + delta[1];
        if (gMpegPictureStructure == MPEG_TOP_FIELD)
            mv[0][1]--;
        else
            mv[0][1]++;
    }
}

int _mbAddressIncrement(void)
{
    int increment = 0;
    int more;
    unsigned int code, bits;

    do {
        code = _ipuVdec(VLC_ADDRESS_INCREMENT);
        switch (code) {
        case MPEG_MB_ADDR_ESCAPE:
            more = 1;
            increment += 33;
            break;
        case MPEG_MB_ADDR_STUFFING:
            more = 1;
            break;
        case MPEG_MB_ADDR_INVALID:
            bits = _peepBit(11);
            if (gMpegIsMpeg2 && bits == 15) {
                _flushBuf(11);
                more = 1;
            } else {
                _Error1("Invalid macroblock_address_increment code(0x%08x)", code);
                gMpegFault = 1;
                return 1;
            }
            break;
        default:
            increment += code;
            more = 0;
            break;
        }
    } while (more);
    return increment;
}

/* Notes that a picture has been written. The first one is number 0 for the caller. */
void _markOutput(void)
{
    MpegDecoder *decoder = gMpegActiveDecoder->sys;

    if (decoder->initialized != 2) {
        decoder->initialized = 2;
        decoder->frameBase = gMpegFrameCount;
    }
    gMpegPictureWritten = 1;
}

/* The time stamps of a picture and the flags of sceMpeg. With a gap set, a picture without a
   time stamp gets one from the picture before. */
void _getPtsDtsFlags(MpegRefImage *picture, long *pts, long *dts, unsigned long *flags)
{
    MpegDecoder *decoder = gMpegActiveDecoder->sys;

    if (decoder->ptsGapSet && picture->pts < 0 && decoder->lastPts >= 0) {
        int fields = decoder->lastFieldCount;
        /* Half a tick is rounded down and up in turn. */
        int extra = (fields & 1) * (decoder->ptsGap & 1) * (decoder->ptsRounding & 1);

        *pts = decoder->lastPts + ((int)((decoder->ptsGap * fields) >> 1) + extra);
        if ((fields & 1) * (decoder->ptsGap & 1))
            ++decoder->ptsRounding;
    } else {
        *pts = picture->pts;
    }
    *dts = picture->dts;
    *flags = ((long)picture->progressiveSequence << 8) | ((long)picture->progressiveFrame << 7) |
             ((long)picture->topFieldFirst << 6) | ((long)picture->repeatFirstField << 5) |
             ((long)picture->structure << 3) | (long)picture->codingType;
}

/* `frame` remains in the signature for callers; the reference image carries the output state. */
void _dispRefImage(MpegRefImage *picture, int frame)
{
    MpegDecoder *decoder = gMpegActiveDecoder->sys;

    _getPtsDtsFlags(picture, &gMpegActiveDecoder->pts, &gMpegActiveDecoder->dts,
                    &gMpegActiveDecoder->flags);
    decoder->lastPts = gMpegActiveDecoder->pts;
    decoder->lastFieldCount = gMpegPictureFieldCounts[(int)(gMpegActiveDecoder->flags >> 5) & 15];
    decoder->displayWidth = picture->displayWidth;
    decoder->displayHeight = picture->displayHeight;
    decoder->centerHorizontal[0] = picture->centerHorizontal[0];
    decoder->centerHorizontal[1] = picture->centerHorizontal[1];
    decoder->centerHorizontal[2] = picture->centerHorizontal[2];
    decoder->centerVertical[0] = picture->centerVertical[0];
    decoder->centerVertical[1] = picture->centerVertical[1];
    decoder->centerVertical[2] = picture->centerVertical[2];
    if (picture->ready == 1) {
        if (decoder->rgb)
            _csc_storeRefImage(picture);
        else
            _cpr8(picture);
        _markOutput();
    }
}

/* `frame` remains in the signature for callers; field order comes from the picture structure. */
void _dispRefImageField(MpegRefImage *top, MpegRefImage *bottom, int frame)
{
    MpegRefImage *first, *second;
    MpegDecoder *decoder = gMpegActiveDecoder->sys;
    int fieldFlag = 0;

    if (gMpegPictureStructure == MPEG_BOTTOM_FIELD) {
        /* A bottom-field callback completes a top-then-bottom pair. */
        first = top;
        second = bottom;
        fieldFlag = 1 << 6;     /* the top field is first */
    } else {
        /* For a top-field picture, preserve the stored pair's bottom-then-top order. */
        first = bottom;
        second = top;
    }
    _getPtsDtsFlags(first, &gMpegActiveDecoder->pts, &gMpegActiveDecoder->dts,
                    &gMpegActiveDecoder->flags);
    decoder->lastPts = gMpegActiveDecoder->pts;
    decoder->lastFieldCount = 1;
    _getPtsDtsFlags(second, &gMpegActiveDecoder->pts2nd, &gMpegActiveDecoder->dts2nd,
                    &gMpegActiveDecoder->flags2nd);
    decoder->lastPts = gMpegActiveDecoder->pts2nd;
    decoder->lastFieldCount = 1;
    gMpegActiveDecoder->flags |= fieldFlag;
    gMpegActiveDecoder->flags2nd |= fieldFlag;
    decoder->displayWidth = first->displayWidth;
    decoder->displayHeight = first->displayHeight;
    decoder->centerHorizontal[0] = first->centerHorizontal[0];
    decoder->centerHorizontal[1] = second->centerHorizontal[1];
    decoder->centerVertical[0] = first->centerVertical[0];
    decoder->centerVertical[1] = second->centerVertical[1];
    if (top->ready == 1 && bottom->ready == 1) {
        /* The fields stand one after the other in the buffer. */
        top->mbHeight *= 2;
        if (decoder->rgb)
            _csc_storeRefImage(top);
        else
            _cpr8(top);
        top->mbHeight >>= 1;
        _markOutput();
    }
}

void _sendIpuCommand(unsigned int command)
{
    sendCommand(command);
}

void _waitIpuIdle(void)
{
    waitWhileBusy();
}

/* Returns the result of the command as well. */
long _waitIpuIdle64(void)
{
    int count = 0;
    long result;

    while ((result = *EE_IPU_CMD_64) < 0 &&
           !(*IPU_CTRL & IPU_CTRL_ECD_M)) {
        if (count++ > 5000) {
            _dispatchMpegCbNodata(gMpegActiveDecoder);
            count = 0;
        }
    }
    return result;
}

/* Decodes a code by one of the tables of the IPU. */
int _ipuVdec(int table)
{
    int command;
    long result, top;
    unsigned int bp;
    volatile unsigned int *bpReg;

    waitWhileBusy();
    command = EE_IPU_VDEC | (table << 26);
    *IPU_CMD = command;
    gMpegBitWindowStale = gMpegCommandMovesStream[command >> 28];
    result = _waitIpuIdle64();

    bpReg = IPU_BP;
    top = *(long *)IPU_TOP;
    bp = *bpReg;
    gMpegBitWindow = (unsigned int)top;
    if (top < 0)
        gMpegCachedBits = -(bp & 31) & 31;
    else
        gMpegCachedBits = 32;
    gMpegFault = (int)result == 0;
    return (short)((int)result & 0xffff);
}

/* The next bits of the stream; they stay in the stream. */
unsigned int _peepBit(int bits)
{
    if (gMpegBitWindowStale || gMpegCachedBits < bits) {
        waitWhileBusy();
        sendCommand(EE_IPU_FDEC);
        gMpegBitWindow = (int)_waitIpuIdle64();
        gMpegCachedBits = 32;
    }
    return gMpegBitWindow >> (32 - bits);
}

void _flushBuf(int bits)
{
    waitWhileBusy();
    sendCommand(EE_IPU_FDEC | bits);
    gMpegBitWindow = (int)_waitIpuIdle64();
    gMpegCachedBits = 32;
}

int _nextBit(int bits)
{
    unsigned int result;

    waitWhileBusy();
    if (gMpegBitWindowStale || gMpegCachedBits < bits) {
        sendCommand(EE_IPU_FDEC);
        gMpegBitWindow = (int)_waitIpuIdle64();
    }
    result = gMpegBitWindow >> (32 - bits);
    gMpegCachedBits = 32;
    sendCommand(EE_IPU_FDEC | bits);
    gMpegBitWindow = (int)_waitIpuIdle64();
    return result;
}

/* Adds a coded difference to one component of a vector; the sum wraps at the range that
   the f_code allows. */
void decode_motion_vector(int *predictor, int rSize, int code, int residual, int fullPel)
{
    int limit = 16 << rSize;
    int value = *predictor;

    if (fullPel)
        value >>= 1;
    if (code > 0) {
        value += ((code - 1) << rSize) + residual + 1;
        if (value >= limit)
            value -= limit << 1;
    } else if (code < 0) {
        value -= ((-code - 1) << rSize) + residual + 1;
        if (value < -limit)
            value += limit << 1;
    }
    *predictor = fullPel ? value << 1 : value;
}

/* Reads motion_vector(). */
void _motionVector(int *predictor, int *dmvector, int hSize, int vSize,
                   int dualPrime, int mvscale, int fullPel)
{
    int code, residual;

    code = _ipuVdec(VLC_MOTION_CODE);
    residual = hSize && code ? _nextBit(hSize) : 0;
    decode_motion_vector(predictor, hSize, code, residual, fullPel);
    if (dualPrime)
        dmvector[0] = _dmVector();

    code = _ipuVdec(VLC_MOTION_CODE);
    residual = vSize && code ? _nextBit(vSize) : 0;
    /* The predictor counts rows of the frame, the vector of a field its own rows. */
    if (mvscale)
        predictor[1] >>= 1;
    decode_motion_vector(predictor + 1, vSize, code, residual, fullPel);
    if (mvscale)
        predictor[1] <<= 1;
    if (dualPrime)
        dmvector[1] = _dmVector();
}

/* Reads motion_vectors() for one direction. */
void _motionVectors(int predictor[2][2][2], int *dmvector, int fieldSelect[2][2],
                    int direction, int vectorCount, int format, int hSize, int vSize,
                    int dualPrime, int mvscale)
{
    if (vectorCount == 1) {
        if (!format && !dualPrime)
            fieldSelect[1][direction] = fieldSelect[0][direction] = _nextBit(1);
        _motionVector(predictor[0][direction], dmvector, hSize, vSize, dualPrime, mvscale, 0);
        predictor[1][direction][0] = predictor[0][direction][0];
        predictor[1][direction][1] = predictor[0][direction][1];
    } else {
        fieldSelect[0][direction] = _nextBit(1);
        _motionVector(predictor[0][direction], dmvector, hSize, vSize, dualPrime, mvscale, 0);
        fieldSelect[1][direction] = _nextBit(1);
        _motionVector(predictor[1][direction], dmvector, hSize, vSize, dualPrime, mvscale, 0);
    }
}

void _nextStartCode(void)
{
    unsigned int skip;

    _waitIpuIdle();
    skip = -(int)(*IPU_BP & 7) & 7;
    if (skip)
        _flushBuf(skip);
    while (_peepBit(24) != 1)
        _flushBuf(8);
}

/* The rest of the header of a slice. */
int _sliceB(void)
{
    gMpegQuantizerScaleCode = _nextBit(5);
    if (_nextBit(1)) {
        gMpegIntraSlice = _nextBit(1);
        _flushBuf(7);
        _extrainfo();
    } else {
        gMpegIntraSlice = 0;
    }
    return 0;
}

/* Reads headers up to that of the next picture and returns its type, or 0 at the end of
   the sequence. */
int _nextHeader(void)
{
    sceMpegCbDataTimeStamp event;
    unsigned int code;

    for (;;) {
        _nextStartCode();
        code = _nextBit(32);
        switch (code) {
        case MPEG_SEQUENCE_HEADER_CODE:
            _sequenceHeader();
            break;
        case MPEG_GROUP_START_CODE:
            _groupOfPicturesHeader();
            break;
        case MPEG_PICTURE_START_CODE:
            _pictureHeader();
            event.type = sceMpegCbTimeStamp;
            event.pts = -1;
            event.dts = -1;
            _dispatchMpegCallback(gMpegActiveDecoder, (sceMpegCbData *)&event);
            gMpegPicturePts = event.pts;
            gMpegPictureDts = event.dts;
            return gMpegPictureCodingType;
        case MPEG_SEQUENCE_END_CODE:
            return MPEG_SEQUENCE_END;
        }
    }
}

void _pictureHeader(void)
{
    gMpegTemporalReference = _nextBit(10);
    gMpegPictureCodingType = _nextBit(3);
    gMpegVbvDelay = _nextBit(16);
    if (gMpegPictureCodingType == MPEG_P_PICTURE || gMpegPictureCodingType == MPEG_B_PICTURE) {
        gMpegFullPelForward = _nextBit(1);
        gMpegForwardFCode = _nextBit(3);
    }
    if (gMpegPictureCodingType == MPEG_B_PICTURE) {
        gMpegFullPelBackward = _nextBit(1);
        gMpegBackwardFCode = _nextBit(3);
    }
    _extrainfo();
    _extensionAndUserData();
    _updateTempTackData();
}

void _extensionAndUserData(void)
{
    unsigned int code, extension;

    _nextStartCode();
    while ((code = _peepBit(32)) == MPEG_EXTENSION_START_CODE ||
           code == MPEG_USER_DATA_START_CODE) {
        if (code == MPEG_EXTENSION_START_CODE) {
            _flushBuf(32);
            extension = _nextBit(4);
            extension = extension <= 10 ? extension : 0;
            gMpegExtensionHandlers[extension]();
            _nextStartCode();
        } else {
            _flushBuf(32);
            _nextStartCode();
        }
    }
}

unsigned int gMpegPictureFieldCounts[16] = { 2, 0, 2, 0, 2, 3, 2, 3, 0, 0, 0, 0, 2, 4, 0, 6 };
int gMpegCommandMovesStream[10] = { 1, 1, 0, 0, 0, 1, 1, 1, 1, 1 };
void (*gMpegExtensionHandlers[11])(void) = {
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
};
