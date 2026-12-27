/* libmpeg reference-image buffer setup, IPU DMA hooks, and picture/slice macroblock decode pipeline. */

#include "mpeg_decode.h"

#define UNCACHED(address)   ((unsigned char *)EE_UNCACHED(address))

/* A frame and its top field start where the buffer does, the bottom field in its middle. */
void _initRefImages(MpegRefImage *forwardFrame, MpegRefImage *backwardFrame,
                    MpegRefImage *bidirFrame, MpegRefImage *forwardTop,
                    MpegRefImage *backwardTop, MpegRefImage *bidirTop,
                    MpegRefImage *forwardBottom, MpegRefImage *backwardBottom,
                    MpegRefImage *bidirBottom, unsigned char *forwardBuffer,
                    unsigned char *backwardBuffer, unsigned char *bidirBuffer)
{
    int pixels = gMpegFrameWidth * gMpegFrameHeight;
    int fieldMbs;
    unsigned int forwardBottomAddr, backwardBottomAddr, bidirBottomAddr;

    forwardFrame->data = UNCACHED(forwardBuffer);
    backwardFrame->data = UNCACHED(backwardBuffer);
    bidirFrame->data = UNCACHED(bidirBuffer);
    forwardTop->data = UNCACHED(forwardBuffer);
    backwardTop->data = UNCACHED(backwardBuffer);
    bidirTop->data = UNCACHED(bidirBuffer);

    fieldMbs = pixels / (2 * 16 * 16);
    forwardBottomAddr = fieldMbs * MPEG_MACROBLOCK_SIZE;
    forwardBottomAddr += (unsigned int)forwardBuffer;
    forwardBottom->data = UNCACHED(forwardBottomAddr);
    backwardBottomAddr = fieldMbs * MPEG_MACROBLOCK_SIZE;
    backwardBottomAddr += (unsigned int)backwardBuffer;
    backwardBottom->data = UNCACHED(backwardBottomAddr);
    bidirBottomAddr = fieldMbs * MPEG_MACROBLOCK_SIZE;
    bidirBottomAddr += (unsigned int)bidirBuffer;
    bidirBottom->data = UNCACHED(bidirBottomAddr);
}

/* Default callback to halt IPU DMA for an sceMpeg instance. */
void _defStopDMA(sceMpeg *mp)
{
    MpegDecoder *decoder = mp->sys;

    sceIpuStopDMA(&decoder->dma);
}

/* Default callback to restart IPU DMA for an sceMpeg instance. */
void _defRestartDMA(sceMpeg *mp)
{
    MpegDecoder *decoder = mp->sys;

    sceIpuRestartDMA(&decoder->dma);
}

#define SLOT gMpegMacroblockQueue.block[index]

/* Writes the macroblock in one slot of the queue to its picture. */
void _doMC(int index)
{
    int i;

    if (SLOT.motion) {
        for (i = 0; i < SLOT.count; i++) {
            SLOT.luma[i](&SLOT.y[i]);
            SLOT.chroma[i](&SLOT.uv[i]);
        }
    }
    if (SLOT.intra && SLOT.skip)
        _Error("intra && skip MB\n");
    if (SLOT.intra)
        _copyRefImage(SLOT.destination, SLOT.samples);
    else if (SLOT.skip)
        _copyRefImage(SLOT.destination, gMpegPrediction);
    else
        _copyAddRefImage(SLOT.destination, gMpegPrediction, SLOT.samples);
}

#undef SLOT

/* Decodes the slices of a picture. Returns 0 when one of them could not be decoded. */
int _pictureData0(int frame)
{
    int count = gMpegMbWidth * gMpegMbHeight;
    int result;

    gMpegMacroblockQueue.unused644 = gMpegMacroblockQueue.current = 0;
    if (gMpegPictureStructure != MPEG_FRAME_PICTURE)
        count >>= 1;
    do {
        result = _slice0(frame, count);
    } while (result == MPEG_SLICE_BAD || result == MPEG_SLICE_NEXT);
    _waitIpuIdle();
    if (!_waitBdecOut())
        result = MPEG_SLICE_BAD_PICTURE;
    while ((*D9_CHCR >> 8) & 1)
        ;
    if (result == MPEG_SLICE_DONE)
        _doMC(!gMpegMacroblockQueue.current);
    if (result == MPEG_SLICE_BAD || result == MPEG_SLICE_BAD_PICTURE)
        _Error("= Skip to the next picture =");
    return result == MPEG_SLICE_DONE;
}

/* Decodes all macroblocks in one MPEG slice, pipelining IPU decode with _doMC on the prior slot. */
int _slice0(int frame, int count)
{
    int pmv[2][2][2], fieldSelect[2][2], dmvector[2];
    int address = 0, increment = 0;
    int mbType, motionType, dctType;
    /* _sliceA0 does not use its first argument. */
    int result = _sliceA0(count, &address, &increment, pmv);

    if (result != MPEG_SLICE_DONE)
        return result;

    gMpegFault = 0;
    for (;;) {
        if (address >= count)
            return MPEG_SLICE_DONE;
        MPEG_CURRENT_BLOCK.skip = 0;
        if (!_waitBdecOut())
            return MPEG_SLICE_BAD_PICTURE;
        if (!increment) {
            /* 23 zero bits announce a start code. */
            if (!_peepBit(23) || gMpegFault) {
                gMpegFault = 0;
                return MPEG_SLICE_NEXT;
            }
            increment = _mbAddressIncrement();
            if (gMpegFault) {
                gMpegFault = 0;
                return MPEG_SLICE_BAD;
            }
        }
        if (address >= count) {
            _Error("Too many macroblocks in picture\n");
            return MPEG_SLICE_BAD_PICTURE;
        }
        if (increment == 1) {
            if (!_decMB0(&mbType, &motionType, &dctType, pmv, fieldSelect, dmvector)) {
                gMpegFault = 0;
                return MPEG_SLICE_BAD;
            }
        } else if (!_skipMB0(pmv, &motionType, fieldSelect, &mbType)) {
            gMpegFault = 0;
            return MPEG_SLICE_BAD_PICTURE;
        }
        if (!_motionComp0(address, increment, mbType, motionType, pmv, fieldSelect, dmvector)) {
            gMpegFault = 0;
            return MPEG_SLICE_BAD_PICTURE;
        }
        /* The macroblock before this one is finished while the IPU works. */
        if (address)
            _doMC(gMpegMacroblockQueue.current ^ 1);
        address++;
        gMpegMacroblockQueue.current ^= 1;
        increment--;
    }
}

/* Double-buffered macroblock decode/motion-compensation queue. */
MpegMacroblockQueue gMpegMacroblockQueue = { { { 0 } }, 0, 0 };
