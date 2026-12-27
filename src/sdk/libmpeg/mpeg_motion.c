/* libmpeg macroblock decoding, slice header parsing, and motion-compensation reference setup. */

#include "ee_cpu.h"
#include "mpeg_decode.h"

/* A macroblock that the stream leaves out: a P picture repeats the reference, a B picture
   moves it by the vectors of the last macroblock. */
int _skipMB0(int pmv[2][2][2], int *motionType, int fieldSelect[2][2], int *mbType)
{
    int success = 1;

    gMpegResetDcPredictors = 1;
    MPEG_CURRENT_BLOCK.skip = 1;
    if (gMpegPictureCodingType == MPEG_P_PICTURE)
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
    if (gMpegPictureStructure == MPEG_FRAME_PICTURE)
        *motionType = MPEG_MOTION_FRAME;
    else {
        *motionType = MPEG_MOTION_FIELD;
        fieldSelect[0][0] = fieldSelect[0][1] = gMpegPictureStructure == MPEG_BOTTOM_FIELD;
    }
    if (gMpegPictureCodingType == MPEG_I_PICTURE) {
        _Error("skiped macroblock in I picure is not allowed");
        success = 0;
    }
    *mbType &= ~MPEG_MB_INTRA;
    return success;
}

/* Reads one macroblock and lets the IPU decode its samples. */
int _decMB0(int *mbType, int *motionType, int *dctType, int pmv[2][2][2],
            int fieldSelect[2][2], int *dmvector)
{
    int count, format, dualPrime, mvscale;
    int coded;

    _macroblockModes0(mbType, motionType, &count, &format, &dualPrime, &mvscale, dctType);
    if (gMpegFault)
        return 0;
    if (*mbType & MPEG_MB_QUANT)
        gMpegQuantizerScaleCode = _nextBit(5);
    if ((*mbType & MPEG_MB_FORWARD) ||
        ((*mbType & MPEG_MB_INTRA) && gMpegConcealmentMotionVectors)) {
        if (gMpegIsMpeg2)
            _motionVectors(pmv, dmvector, fieldSelect, 0, count, format,
                           gMpegMotionFCodes[0] - 1, gMpegMotionFCodes[1] - 1, dualPrime, mvscale);
        else
            _motionVector(pmv[0][0], dmvector, gMpegForwardFCode - 1, gMpegForwardFCode - 1,
                          0, 0, gMpegFullPelForward);
    }
    if (gMpegFault)
        return 0;
    if (*mbType & MPEG_MB_BACKWARD) {
        if (gMpegIsMpeg2)
            _motionVectors(pmv, dmvector, fieldSelect, 1, count, format,
                           gMpegMotionFCodes[2] - 1, gMpegMotionFCodes[3] - 1, 0, mvscale);
        else
            _motionVector(pmv[0][1], dmvector, gMpegBackwardFCode - 1, gMpegBackwardFCode - 1,
                          0, 0, gMpegFullPelBackward);
    }
    if (gMpegFault)
        return 0;
    if ((*mbType & MPEG_MB_INTRA) && gMpegConcealmentMotionVectors)
        _flushBuf(1);           /* marker bit */
    gMpegMacroblockIntra = *mbType & MPEG_MB_INTRA;
    coded = (*mbType & MPEG_MB_PATTERN) || gMpegMacroblockIntra;
    if (coded) {
        *D3_MADR = EE_PHYSICAL(MPEG_CURRENT_BLOCK.samples) | EE_DMA_SCRATCHPAD;
        *D3_QWC = MPEG_MACROBLOCK_SIZE * 2 / 16;
        *D3_CHCR = EE_DMA_START;
        _waitIpuIdle();
        _sendIpuCommand((gMpegMacroblockIntra << 27 | *dctType << 25) |
                        (EE_IPU_BDEC | gMpegResetDcPredictors << 26) |
                        gMpegQuantizerScaleCode << 16);
    } else {
        MPEG_CURRENT_BLOCK.skip = 1;
    }
    gMpegResetDcPredictors = 0;
    if (gMpegFault)
        return 0;
    if (!(*mbType & MPEG_MB_INTRA))
        gMpegResetDcPredictors = 1;
    if ((*mbType & MPEG_MB_INTRA) && !gMpegConcealmentMotionVectors) {
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
        pmv[0][1][0] = pmv[0][1][1] = pmv[1][1][0] = pmv[1][1][1] = 0;
    }
    if (gMpegPictureCodingType == MPEG_P_PICTURE &&
        !(*mbType & (MPEG_MB_FORWARD | MPEG_MB_INTRA))) {
        pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
        if (gMpegPictureStructure == MPEG_FRAME_PICTURE)
            *motionType = MPEG_MOTION_FRAME;
        else {
            *motionType = MPEG_MOTION_FIELD;
            fieldSelect[0][0] = gMpegPictureStructure == MPEG_BOTTOM_FIELD;
        }
    }
    return 1;
}

/* Fetches a macroblock's 2x2 reference tiles into scratchpad via uncached D9 REF/REFE chain DMA
   and records the destination macroblock address. */
int _motionComp0(int address, int increment, int mbType, int motionType,
                 int pmv[2][2][2], int fieldSelect[2][2], int *dmvector)
{
    int col = address % gMpegMbWidth;
    int row = address / gMpegMbWidth;
    int x = col << 4, y = row << 4;
    int intra = mbType & MPEG_MB_INTRA;

    if (intra) {
        while ((*D9_CHCR >> 8) & 1)
            ;
        MPEG_CURRENT_BLOCK.motion = 0;
    } else {
        ee_u64 *tag;
        int i, count;
        unsigned int tadr;

        if (motionType < 1 || motionType > 3) {
            _Error1("Invalid modion type -- ignored(%d)", motionType);
            gMpegFault = 1;
            return 0;
        }
        _getAllRefs(x, y, mbType, motionType, pmv, fieldSelect, dmvector);
        while ((*D9_CHCR >> 8) & 1)
            ;
        tag = (ee_u64 *)EE_UNCACHED(gMpegReferenceDmaTags);
        count = MPEG_CURRENT_BLOCK.count;
        for (i = 0; i < count; i++) {
            unsigned int left = EE_PHYSICAL(MPEG_CURRENT_BLOCK.src[i]);
            unsigned int right = EE_PHYSICAL(MPEG_CURRENT_BLOCK.nextSrc[i]);
            int id = i == count - 1 ? 0 : 3;

            tag[0] = ((ee_u64)left << 32) | (3 << 28) | (2 * MPEG_MACROBLOCK_SIZE / 16);
            tag[2] = ((ee_u64)right << 32) | ((ee_u64)id << 28) | (2 * MPEG_MACROBLOCK_SIZE / 16);
            tag += 4;
        }
        eeSync();
        *D9_SADR = (unsigned int)MPEG_CURRENT_BLOCK.references;
        tadr = EE_PHYSICAL(gMpegReferenceDmaTags);
        *D9_TADR = tadr;
        *D9_QWC = 0;
        *D9_CHCR = EE_DMA_START | EE_DMA_CHAIN | EE_DMA_FROM_MEMORY;
        MPEG_CURRENT_BLOCK.motion = 1;
    }
    if (increment == 1 && (mbType & (MPEG_MB_PATTERN | MPEG_MB_INTRA)))
        MPEG_CURRENT_BLOCK.adjacent = 1;
    else
        MPEG_CURRENT_BLOCK.adjacent = 0;
    MPEG_CURRENT_BLOCK.intra = intra;
    if (gMpegPictureStructure == MPEG_FRAME_PICTURE) {
        MpegRefImage *picture = gMpegCurrentPicture;
        MPEG_CURRENT_BLOCK.destination =
            picture->data + (col * picture->mbHeight + row) * MPEG_MACROBLOCK_SIZE;
    } else {
        MpegRefImage *picture = gMpegPictureStructure == MPEG_BOTTOM_FIELD
                                    ? gMpegCurrentBottomField
                                    : gMpegCurrentTopField;
        MPEG_CURRENT_BLOCK.destination =
            picture->data + (col * picture->mbHeight + row) * MPEG_MACROBLOCK_SIZE;
    }
    return 1;
}

/* The header of a slice up to the address of its first macroblock. */
int _sliceA0(int count, int *address, int *increment, int pmv[2][2][2])
{
    unsigned int code;
    int extension;

    gMpegFault = 0;
    _nextStartCode();
    code = _peepBit(32);
    if (code < MPEG_SLICE_START_CODE_MIN || code > MPEG_SLICE_START_CODE_MAX) {
        _Error("code < SLICE_START_CODE_A || code > SLICE_START_CODE_B\n");
        return MPEG_SLICE_BAD_PICTURE;
    }
    _flushBuf(32);
    extension = _sliceB();
    *increment = _mbAddressIncrement();
    if (gMpegFault) {
        _Error("_sliceA0(): error happens\n");
        return MPEG_SLICE_BAD;
    }
    *address = ((extension << 7) + (code & 255) - 1) * gMpegMbWidth + *increment - 1;
    *increment = 1;
    gMpegResetDcPredictors = 1;
    pmv[0][0][0] = pmv[0][0][1] = pmv[1][0][0] = pmv[1][0][1] = 0;
    pmv[0][1][0] = pmv[0][1][1] = pmv[1][1][0] = pmv[1][1][1] = 0;
    return MPEG_SLICE_DONE;
}

/* Reads macroblock_modes() and derives how many vectors follow in which format. */
void _macroblockModes0(int *mbType, int *motionType, int *vectorCount,
                       int *frameFormat, int *dualPrime, int *verticalScale, int *dctType)
{
    int motion = MPEG_MOTION_NONE, frame;
    int count, dual, scale, dct;
    int type = _mbType();

    if (gMpegFault)
        return;

    if (type & (MPEG_MB_FORWARD | MPEG_MB_BACKWARD)) {
        if (gMpegPictureStructure == MPEG_FRAME_PICTURE && gMpegFramePredFrameDct)
            motion = MPEG_MOTION_FRAME;
        else
            motion = _nextBit(2);
    } else if ((type & MPEG_MB_INTRA) && gMpegConcealmentMotionVectors) {
        motion =
            gMpegPictureStructure == MPEG_FRAME_PICTURE ? MPEG_MOTION_FRAME : MPEG_MOTION_FIELD;
    }
    if (gMpegPictureStructure == MPEG_FRAME_PICTURE) {
        count = motion == MPEG_MOTION_FIELD ? 2 : 1;
        frame = motion == MPEG_MOTION_FRAME;
    } else {
        count = motion == MPEG_MOTION_HALVES ? 2 : 1;
        frame = 0;
    }
    dual = motion == MPEG_MOTION_DUAL_PRIME;
    scale = !frame && gMpegPictureStructure == MPEG_FRAME_PICTURE;
    if (gMpegPictureStructure == MPEG_FRAME_PICTURE && !gMpegFramePredFrameDct)
        dct = (type & (MPEG_MB_PATTERN | MPEG_MB_INTRA)) ? _nextBit(1) : 0;
    else
        dct = 0;
    *mbType = type;
    *motionType = motion;
    *vectorCount = count;
    *frameFormat = frame;
    *dualPrime = dual;
    *verticalScale = scale;
    *dctType = dct;
}

/* Adds one reference to the current macroblock: which macroblocks of the picture it reads, and
   for luma and chroma the first samples, how many rows the upper and the lower macroblock
   give, and the routine for the half samples. */
void _getRef0(MpegRefImage *picture, int refField, int destinationField, int offset, int height,
              int x, int y, int dx, int dy, int field, int average)
{
    short *destination = gMpegPrediction;
    int px, py, halfX, halfY, lumaIndex, chromaIndex;
    int mx, my, cx, cy, mb;
    int uvOffset, uvHeight, uvDx, uvDy;
    int i = MPEG_CURRENT_BLOCK.count;
    MpegMotion *lum = &MPEG_CURRENT_BLOCK.y[i];
    MpegMotion *chr = &MPEG_CURRENT_BLOCK.uv[i];
    unsigned char *base, *uvBase, *data;

    px = (dx >> 1) + x;
    if (field)
        py = ((dy >> 1) << 1) + (y + (offset + refField));
    else
        py = (dy >> 1) + (y + (offset + refField));
    mx = px >> 4;
    my = py >> 4;
    mb = mx * picture->mbHeight + my;
    py -= my << 4;
    halfX = dx & 1;
    halfY = dy & 1;
    lum->shift = px - (mx << 4);
    lum->destination = destination + ((destinationField + offset) << 4);
    if (halfY) {
        if (py + (height << field) >= 16) {
            lum->first = (16 >> field) - (py >> field) - 1;
            lum->second = height - lum->first;
        } else {
            lum->first = height;
            lum->second = 0;
        }
    } else {
        if (py + (height << field) > 16) {
            lum->first = (16 >> field) - (py >> field);
            lum->second = height - lum->first;
        } else {
            lum->first = height;
            lum->second = 0;
        }
    }
    base = MPEG_CURRENT_BLOCK.references[i];
    lum->left = base + (py << 4);
    lum->right = base + (2 * MPEG_MACROBLOCK_SIZE + (py << 4));
    lum->stride = 16 << field;
    lumaIndex = (average << 2) | (halfX << 1) | halfY;

    uvDx = dx / 2;
    uvDy = dy / 2;
    uvOffset = offset >> 1;
    uvHeight = height >> 1;
    px = (uvDx >> 1) + (x >> 1);
    if (field)
        py = ((uvDy >> 1) << 1) + ((y >> 1) + (uvOffset + refField));
    else
        py = (uvDy >> 1) + ((y >> 1) + (uvOffset + refField));
    cx = px >> 3;
    cy = py >> 3;
    py -= cy << 3;
    halfX = uvDx & 1;
    halfY = uvDy & 1;
    chr->shift = px - (cx << 3);
    chr->destination = destination + MPEG_LUMA_SIZE + ((destinationField + uvOffset) << 3);
    if (halfY) {
        if (py + (uvHeight << field) >= 8) {
            chr->first = (8 >> field) - (py >> field) - 1;
            chr->second = uvHeight - chr->first;
        } else {
            chr->first = uvHeight;
            chr->second = 0;
        }
    } else {
        if (py + (uvHeight << field) > 8) {
            chr->first = (8 >> field) - (py >> field);
            chr->second = uvHeight - chr->first;
        } else {
            chr->first = uvHeight;
            chr->second = 0;
        }
    }
    uvBase = base + (((cx - mx) << 1) + (cy - my)) * MPEG_MACROBLOCK_SIZE;
    data = picture->data;
    chr->left = uvBase + (MPEG_LUMA_SIZE + (py << 3));
    chr->right = uvBase + (2 * MPEG_MACROBLOCK_SIZE + MPEG_LUMA_SIZE + (py << 3));
    chr->stride = 8 << field;
    chromaIndex = (average << 2) | (halfX << 1) | halfY;
    MPEG_CURRENT_BLOCK.src[i] = data + mb * MPEG_MACROBLOCK_SIZE;
    MPEG_CURRENT_BLOCK.nextSrc[i] = data + (mb + picture->mbHeight) * MPEG_MACROBLOCK_SIZE;
    MPEG_CURRENT_BLOCK.luma[i] = gMpegLumaPredictors[lumaIndex];
    MPEG_CURRENT_BLOCK.chroma[i] = gMpegChromaPredictors[chromaIndex];
    MPEG_CURRENT_BLOCK.count++;
}

/* Half-pel luma and chroma motion-compensation predictor tables indexed by (average, halfX, halfY). */
MpegPredictor *gMpegLumaPredictors[8] = {
    _rix_000, _rix_001, _rix_010, _rix_011, _rix_100, _rix_101, _rix_110, _rix_111
};
MpegPredictor *gMpegChromaPredictors[8] = {
    _ri0_000, _ri0_001, _ri0_010, _ri0_011, _ri0_100, _ri0_101, _ri0_110, _ri0_111
};
