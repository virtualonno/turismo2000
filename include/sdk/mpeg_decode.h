#ifndef MPEG_DECODE_H
#define MPEG_DECODE_H

/* Private records, variables and routines of libmpeg. The variables and values that stand in
   the bitstream are named as in the MPEG-2 video standard (ISO/IEC 13818-2). */

#include <stdio.h>
#include <libmpeg.h>
#include "ee_hw_regs.h"
#include "ee_scalar.h"

/* Start codes. */
enum {
    MPEG_PICTURE_START_CODE = 0x100,
    MPEG_SLICE_START_CODE_MIN = 0x101,
    MPEG_SLICE_START_CODE_MAX = 0x1af,
    MPEG_USER_DATA_START_CODE = 0x1b2,
    MPEG_SEQUENCE_HEADER_CODE = 0x1b3,
    MPEG_EXTENSION_START_CODE = 0x1b5,
    MPEG_SEQUENCE_END_CODE = 0x1b7,
    MPEG_GROUP_START_CODE = 0x1b8,
    MPEG_PROGRAM_END_CODE = 0x1b9,
    MPEG_PACK_START_CODE = 0x1ba,
    MPEG_SYSTEM_HEADER_START_CODE = 0x1bb
};

enum {
    MPEG_SEQUENCE_END = 0,
    MPEG_I_PICTURE = 1,
    MPEG_P_PICTURE,
    MPEG_B_PICTURE,
    MPEG_D_PICTURE
};                                      /* picture_coding_type and _nextHeader() result */
enum { MPEG_TOP_FIELD = 1, MPEG_BOTTOM_FIELD, MPEG_FRAME_PICTURE };    /* picture_structure */

/* The bits of a macroblock type. */
enum {
    MPEG_MB_INTRA = 1,
    MPEG_MB_PATTERN = 2,
    MPEG_MB_BACKWARD = 4,
    MPEG_MB_FORWARD = 8,
    MPEG_MB_QUANT = 16
};

/* How a macroblock moves: in a frame picture as two fields or as a frame, in a field picture
   as one field or as two halves. */
enum {
    MPEG_MOTION_NONE = 0,
    MPEG_MOTION_FIELD = 1,
    MPEG_MOTION_FRAME = 2,
    MPEG_MOTION_HALVES = 2,
    MPEG_MOTION_DUAL_PRIME = 3
};

/* How the decoding of a slice, or of its header, ends. */
enum {
    MPEG_SLICE_DONE,                    /* and with it the picture */
    MPEG_SLICE_BAD,
    MPEG_SLICE_BAD_PICTURE,
    MPEG_SLICE_NEXT
};

/* A macroblock covers 16 by 16 pixels. In memory it has 256 bytes of luma and twice 64 of
   chroma, and four bytes a pixel as RGB. */
#define MPEG_LUMA_SIZE          256
#define MPEG_MACROBLOCK_SIZE    384
#define MPEG_RGB_SIZE           1024

/* The memory that the caller of sceMpegCreate provides. */
typedef struct {
    unsigned int base, size;
    unsigned int cursor, mark;
} MpegWorkArea;

enum { MPEG_STREAM_TYPE_COUNT = 10 };   /* entries of gMpegStreamCodeTable */

/* Masks of MpegStreamCode matching 5-byte private sub-IDs, 2-byte DVD IDs, or 1-byte stream_id. */
#define MPEG_STREAM_MASK_FULL       0xffffffffffUL
#define MPEG_STREAM_MASK_SUBSTREAM  0xffff000000UL
#define MPEG_STREAM_MASK_STREAM_ID  0xff00000000UL

/* How the packets of one kind of stream are told from others. */
typedef struct {
    ee_u64 id, mask;
} MpegStreamCode;

/* A callback for one stream of the program stream. */
typedef struct MpegStream {
    ee_u64 id, mask;
    sceMpegCallback callback;
    void *arg;
    struct MpegStream *next;
} MpegStream;

/* What sceMpeg.sys points to, at the start of the work area. */
typedef struct {
    int end;
    int refCount;                       /* pictures since the last flush */
    int initialized;                    /* 2 once a picture has been written */
    struct {
        sceMpegCallback callback;
        void *arg;
    } handlers[sceMpegCbStr + 1];
    MpegStream *streams;
    int streamCount;
    sceIpuDmaEnv dma;                   /* while the DMA is stopped */
    /* A picture without a time stamp gets the last one plus this gap for each frame. */
    int ptsGapSet;
    long ptsGap;
    int lastPts;
    long lastFieldCount;                /* fields that the last picture is shown for */
    int ptsRounding;
    int ni, np, nb;                     /* pictures of each type to decode, -1 for all */
    int pictureCounts[3];               /* of each type since the last I picture */
    int frameBase;
    int rgb;                            /* to convert the colours */
    int centerHorizontal[3], centerVertical[3];
    int displayWidth, displayHeight;
    unsigned char *buffers[3];
    MpegWorkArea area;
} MpegDecoder;

/* A picture in memory, either a frame or one of its fields. */
typedef struct {
    unsigned char *data;                /* macroblocks, column by column */
    int width, height;
    int mbWidth, mbHeight;
    long pts, dts;
    int ready;
    int codingType, structure;
    int progressiveSequence, progressiveFrame;
    int topFieldFirst, repeatFirstField;
    int centerHorizontal[3], centerVertical[3];
    int displayWidth, displayHeight;
} MpegRefImage;

/* Samples to predict from one reference. Each plane has at most two vertical spans. Stride and
   shift count source bytes; the destination holds one halfword per sample. */
typedef struct {
    short *destination;
    int shift, first, second, stride;
    unsigned char *left, *right;
} MpegMotion;

typedef void MpegPredictor(MpegMotion *motion);

/* A reference has two by two macroblocks, so that the block to predict can lie between them. */
typedef struct {
    unsigned char (*references)[4 * MPEG_MACROBLOCK_SIZE];      /* in the scratchpad */
    short *samples;
    unsigned char *src[4], *nextSrc[4];
    MpegPredictor *luma[4], *chroma[4];
    MpegMotion y[4], uv[4];
    unsigned char *destination;
    int count;                          /* of the references */
    int intra;
    int adjacent;                       /* to the one before, and coded; read nowhere */
    int motion;                         /* the references are on their way */
    int skip;                           /* no samples of its own */
} MpegMacroblock;

/* While the IPU decodes one macroblock, the EE predicts the one before. */
typedef struct {
    MpegMacroblock block[2];
    int current;
    int unused644;                      /* set to 0, never read */
} MpegMacroblockQueue;

/* The macroblock that is being decoded. */
#define MPEG_CURRENT_BLOCK gMpegMacroblockQueue.block[gMpegMacroblockQueue.current]

typedef struct {
    unsigned char references[4][4 * MPEG_MACROBLOCK_SIZE];
    short samples[MPEG_MACROBLOCK_SIZE];
} MpegScratchBuffer;

/* Double-buffered scratchpad reference/sample blocks at EE_SCRATCHPAD (0x70000000),
   immediately followed by the 384-halfword prediction block at +0x3600. */
#define MPEG_SCRATCH_BUFFERS    ((MpegScratchBuffer *)EE_SCRATCHPAD)
#define MPEG_SCRATCH_PREDICTION ((short *)(MPEG_SCRATCH_BUFFERS + 2))

/* The end of a color conversion that takes two commands, for the DMA handler. */
typedef struct {
    volatile int phase;
    unsigned int address;
    int qwc;
    int blocks;
} MpegCscTransfer;

typedef struct {
    ee_u64 window;
    const unsigned char *start, *next;
    unsigned int available;
    ee_u64 position;
    const unsigned char *base, *end;    /* of a ring buffer */
    int size;
} MpegBitStream;

/* The decoder at work and its input. */
extern sceMpeg *gMpegActiveDecoder;
extern unsigned char *gMpegInputData;
extern int gMpegInputSize;
extern unsigned char *gMpegOutputImage;
extern int gMpegPictureWritten;
extern int gMpegFault;                          /* a code was not valid */
extern int gMpegIsMpeg2;
extern int gMpegNeverRead;

/* The bits after those that were read last. */
extern unsigned int gMpegBitWindow;
extern int gMpegCachedBits;
extern int gMpegBitWindowStale;
extern int gMpegCommandMovesStream[10];         /* for each command of the IPU */

/* sequence_header() and its extensions */
extern int gMpegHorizontalSize, gMpegVerticalSize;
extern int gMpegAspectRatioCode, gMpegFrameRateCode;
extern int gMpegBitRateValue, gMpegVbvBufferSize, gMpegConstrainedParameters;
extern int gMpegLoadIntraMatrix, gMpegLoadNonIntraMatrix;
extern int gMpegProfileAndLevel, gMpegProgressiveSequence, gMpegChromaFormat;
extern int gMpegLowDelay, gMpegFrameRateExtensionN, gMpegFrameRateExtensionD;
extern int gMpegVideoFormat, gMpegColorDescription, gMpegColorPrimaries;
extern int gMpegTransferCharacteristics, gMpegMatrixCoefficients;
extern int gMpegDisplayWidth, gMpegDisplayHeight;
extern unsigned char gMpegDefaultIntraMatrix[64], gMpegDefaultNonIntraMatrix[64];

/* group_of_pictures_header() */
extern int gMpegDropFrameFlag, gMpegTimeCodeHours, gMpegTimeCodeMinutes;
extern int gMpegTimeCodeSeconds, gMpegTimeCodePictures;
extern int gMpegClosedGop, gMpegBrokenLink;

/* picture_header() and its extensions */
extern int gMpegTemporalReference, gMpegPictureCodingType, gMpegVbvDelay;
extern int gMpegFullPelForward, gMpegForwardFCode;
extern int gMpegFullPelBackward, gMpegBackwardFCode;
extern int gMpegMotionFCodes[4];
extern int gMpegIntraDcPrecision, gMpegPictureStructure;
extern int gMpegTopFieldFirst, gMpegFramePredFrameDct, gMpegConcealmentMotionVectors;
extern int gMpegQuantizerScaleType, gMpegIntraVlcFormat, gMpegAlternateScan;
extern int gMpegRepeatFirstField, gMpegChroma420Type, gMpegProgressiveFrame;
extern int gMpegCompositeDisplay, gMpegVAxis, gMpegFieldSequence;
extern int gMpegSubCarrier, gMpegBurstAmplitude, gMpegSubCarrierPhase;
extern int gMpegFrameCenterHorizontal[], gMpegFrameCenterVertical[];
extern int gMpegCopyrightFlag, gMpegCopyrightIdentifier, gMpegOriginalOrCopy;
extern int gMpegCopyrightNumber1, gMpegCopyrightNumber2, gMpegCopyrightNumber3;
extern long gMpegPicturePts, gMpegPictureDts;

/* The number of the picture in the order of display, and what it is made from. */
extern int gMpegFrameNumber, gMpegFrameNumberBase, gMpegHighestFrameNumber;
extern int gMpegTemporalReferenceReset, gMpegTemporalReferenceWrapped;
extern int gMpegPreviousTemporalReference;

/* slice() and macroblock() */
extern int gMpegQuantizerScaleCode, gMpegIntraSlice;
extern int gMpegMacroblockIntra, gMpegResetDcPredictors;

/* The size of the frames that are decoded. */
extern int gMpegFrameWidth, gMpegFrameHeight, gMpegMbWidth, gMpegMbHeight;
extern int gMpegChromaWidth, gMpegChromaHeight;
extern int gMpegFrameCount, gMpegSecondField;

/* The three buffers. Their records change roles through the pointers below. */
extern MpegRefImage gMpegRefImage0, gMpegRefImage1, gMpegRefImage2;
extern MpegRefImage gMpegTopRefImage0, gMpegTopRefImage1, gMpegTopRefImage2;
extern MpegRefImage gMpegBottomRefImage0, gMpegBottomRefImage1, gMpegBottomRefImage2;
extern MpegRefImage *gMpegForwardReferencePicture, *gMpegBackwardReferencePicture;
extern MpegRefImage *gMpegFirstReferenceTopField, *gMpegFirstReferenceBottomField;
extern MpegRefImage *gMpegSecondReferenceTopField, *gMpegSecondReferenceBottomField;
extern MpegRefImage *gMpegCurrentPicture;
extern MpegRefImage *gMpegCurrentTopField, *gMpegCurrentBottomField;
extern MpegRefImage *gMpegBPicture, *gMpegBTopField, *gMpegBBottomField;
extern unsigned int gMpegPictureFieldCounts[16];    /* fields that a picture is shown for */

/* Motion compensation. The predictors are chosen by average * 4 + halfX * 2 + halfY. */
extern MpegMacroblockQueue gMpegMacroblockQueue;
extern MpegScratchBuffer *gMpegScratchBuffers;
extern short *gMpegPrediction;
extern ee_u64 *gMpegReferenceDmaTags;
extern MpegPredictor *gMpegLumaPredictors[], *gMpegChromaPredictors[];
extern MpegCscTransfer gMpegCscTransfer;
extern int gMpegCscHandlerError;

extern void (*gMpegExtensionHandlers[])(void);      /* by extension_start_code_identifier */

/* The program stream. */
extern MpegStreamCode gMpegStreamCodeTable[MPEG_STREAM_TYPE_COUNT];     /* by sceMpegStrType */
extern unsigned char gMpegPesFlagBitCounts[16];

/* mpeg_stream.c */
int _dispatchMpegCallback(sceMpeg *mp, sceMpegCbData *data);
int _dispatchMpegCbNodata(sceMpeg *mp);
unsigned char *_alalcAlloc(MpegWorkArea *area, unsigned int size, unsigned int align);

/* mpeg_sequence.c */
void _ErrMessage(const char *message);
void _Error1(const char *format, unsigned int code);
void _Error(const char *message);
void _sendDataToIPU(unsigned char *data, int size);
int _RefImageInit(MpegRefImage *picture, int width, int height);
void _sequenceHeader(void);
void _setDefaultQM(unsigned int command, const unsigned char *matrix);
void _sequenceExtension(void);
void _sequenceDisplayExtension(void);
void _sequenceScalableExtension(void);
void _unrecognizedExtension(void) __asm__("_unknown_extension");
void _pictureSpatialScalableExtension(void);
void _pictureTemporalScalableExtension(void);
void _initSeq(sceMpeg *mp);

/* mpeg_dma.c */
void _initRefImages(MpegRefImage *forwardFrame, MpegRefImage *backwardFrame,
                    MpegRefImage *bidirFrame, MpegRefImage *forwardTop,
                    MpegRefImage *backwardTop, MpegRefImage *bidirTop,
                    MpegRefImage *forwardBottom, MpegRefImage *backwardBottom,
                    MpegRefImage *bidirBottom, unsigned char *forwardBuffer,
                    unsigned char *backwardBuffer, unsigned char *bidirBuffer);
void _defStopDMA(sceMpeg *mp);
void _defRestartDMA(sceMpeg *mp);
void _doMC(int index);
int _pictureData0(int frame);
int _slice0(int frame, int count);

/* mpeg_motion.c */
int _skipMB0(int pmv[2][2][2], int *motionType, int fieldSelect[2][2], int *mbType);
int _decMB0(int *mbType, int *motionType, int *dctType, int pmv[2][2][2],
            int fieldSelect[2][2], int *dmvector);
int _motionComp0(int address, int increment, int mbType, int motionType, int pmv[2][2][2],
                 int fieldSelect[2][2], int *dmvector);
int _sliceA0(int count, int *address, int *increment, int pmv[2][2][2]);
void _macroblockModes0(int *mbType, int *motionType, int *vectorCount, int *frameFormat,
                       int *dualPrime, int *verticalScale, int *dctType);
void _getRef0(MpegRefImage *picture, int refField, int destinationField, int offset, int height,
              int x, int y, int dx, int dy, int field, int average);

/* mm.s */
void _rix_000(MpegMotion *motion);
void _rix_001(MpegMotion *motion);
void _rix_010(MpegMotion *motion);
void _rix_011(MpegMotion *motion);
void _rix_100(MpegMotion *motion);
void _rix_101(MpegMotion *motion);
void _rix_110(MpegMotion *motion);
void _rix_111(MpegMotion *motion);
void _ri0_000(MpegMotion *motion);
void _ri0_001(MpegMotion *motion);
void _ri0_010(MpegMotion *motion);
void _ri0_011(MpegMotion *motion);
void _ri0_100(MpegMotion *motion);
void _ri0_101(MpegMotion *motion);
void _ri0_110(MpegMotion *motion);
void _ri0_111(MpegMotion *motion);
void _copyRefImage(unsigned char *destination, short *samples);
void _copyAddRefImage(unsigned char *destination, short *prediction, short *samples);

/* mpeg_slice.c */
void _ipuSetMPEG1(unsigned int enabled);
int _waitBdecOut(void);
void _getAllRefs(int x, int y, int mbType, int motionType, int pmv[2][2][2],
                 int fieldSelect[2][2], int *dmvector);
int _mbType(void);
int _dmVector(void);
void _dualPrimeVector(int mv[2][2], int *delta, int x, int y);
int _mbAddressIncrement(void);
void _markOutput(void);
void _getPtsDtsFlags(MpegRefImage *picture, long *pts, long *dts,
                     unsigned long *flags);
void _dispRefImage(MpegRefImage *picture, int frame);
void _dispRefImageField(MpegRefImage *top, MpegRefImage *bottom, int frame);
void _sendIpuCommand(unsigned int command);
void _waitIpuIdle(void);
long _waitIpuIdle64(void);
int _ipuVdec(int table);
unsigned int _peepBit(int bits);
void _flushBuf(int bits);
int _nextBit(int bits);
void decode_motion_vector(int *predictor, int rSize, int code, int residual, int fullPel);
void _motionVector(int *predictor, int *dmvector, int hSize, int vSize, int dualPrime,
                   int mvscale, int fullPel);
void _motionVectors(int predictor[2][2][2], int *dmvector, int fieldSelect[2][2], int direction,
                    int vectorCount, int format, int hSize, int vSize, int dualPrime,
                    int mvscale);
void _nextStartCode(void);
int _sliceB(void);
int _nextHeader(void);
void _pictureHeader(void);
void _extensionAndUserData(void);

/* mpeg_picture.c */
void _pictureCodingExtension(void);
void _extrainfo(void);
void _updateTempTackData(void);
void _groupOfPicturesHeader(void);
void _quantMatrixExtension(void);
void _pictureDisplayExtension(void);
void _copyrightExtension(void);
int _decPicture(int frame, int refCount);
void _outputFrame(int frame, int enabled);
int _updateRefImage(void);
void _cpr8(MpegRefImage *picture);
int _copyThroughSpr(unsigned char *destination, const unsigned char *src, int size);
void _csc_storeRefImage(MpegRefImage *picture);
void _sysbitInit(MpegBitStream *stream, const unsigned char *start, const unsigned char *base, int size);
int _sysbitNext(MpegBitStream *stream, int count);
void _sysbitFlush(MpegBitStream *stream, int count);
unsigned int _sysbitGet(MpegBitStream *stream, int count);
int _sysbitMarker(MpegBitStream *stream);
void _sysbitJump(MpegBitStream *stream, int bytes);
const unsigned char *_sysbitPtr(MpegBitStream *stream, int offset);

#endif
