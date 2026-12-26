/* The variables of libmpeg, behind two literals of libpad.
 * Section: .sdata (0x002B2CF8..0x002B2EF8, 512 bytes)
 */

#include "mpeg_decode.h"

typedef volatile unsigned int EeRegister;

struct MpegSmallData {
    char padRequestBusy[8];
    char padRequestFailed[8];

    MpegScratchBuffer *scratchBuffers;
    void *outputImage;
    ee_u64 *referenceDmaTags;
    short *prediction;
    sceMpeg *activeDecoder;
    unsigned char *inputData;
    int bitWindowStale;
    int unused44;
    EeRegister *unusedRegisters[11];
    int inputSize;
    int frameCount;
    int fault;
    int frameWidth, frameHeight;
    int chromaWidth, chromaHeight;
    int secondField;

    int horizontalSize, verticalSize;
    int mbWidth, mbHeight;
    int aspectRatioCode, frameRateCode;
    int bitRateValue, vbvBufferSize, constrainedParameters;
    int profileAndLevel, progressiveSequence, chromaFormat, lowDelay;
    int frameRateExtensionN, frameRateExtensionD;
    int videoFormat, colorDescription, colorPrimaries;
    int transferCharacteristics, matrixCoefficients;
    int displayWidth, displayHeight;

    int temporalReference, pictureCodingType, vbvDelay;
    int fullPelForward, forwardFCode, fullPelBackward, backwardFCode;
    int intraDcPrecision, pictureStructure, topFieldFirst;
    int framePredFrameDct, concealmentMotionVectors, intraVlcFormat;
    int repeatFirstField, chroma420Type, progressiveFrame;
    int compositeDisplay, vAxis, fieldSequence, subCarrier, burstAmplitude, subCarrierPhase;
    int copyrightFlag, copyrightIdentifier, originalOrCopy;
    int copyrightNumberHigh, copyrightNumberMid, copyrightNumberLow;

    int dropFrameFlag, timeCodeHours, timeCodeMinutes, timeCodeSeconds, timeCodePictures;
    int closedGop, brokenLink;
    int frameNumber;

    int macroblockIntra, resetDcPredictors, quantizerScaleCode;

    MpegRefImage *forwardReferencePicture, *backwardReferencePicture;
    MpegRefImage *currentPicture, *bPicture;
    MpegRefImage *firstReferenceTopField, *secondReferenceTopField;
    MpegRefImage *currentTopField, *bTopField;
    MpegRefImage *firstReferenceBottomField, *secondReferenceBottomField;
    MpegRefImage *currentBottomField, *bBottomField;
    int neverRead;
    int pictureWritten;
    long picturePts, pictureDts;

    unsigned int bitWindow;
    int cachedBits;
    int loadIntraMatrix, loadNonIntraMatrix;
    int unused456[2];
    int isMpegTwo;
    int quantizerScaleType;
    int alternateScan;
    int unused476;
    int intraSlice;
    int frameNumberBase, highestFrameNumber;
    int temporalReferenceReset, temporalReferenceWrapped, previousTemporalReference;
    int cscHandlerError;
    int unused508;
};

struct MpegSmallData gMpegSmallData __attribute__((section(".sdata"), aligned(8))) = {
    .padRequestBusy = "BUSY",
    .padRequestFailed = "FAILED",
    .scratchBuffers = MPEG_SCRATCH_BUFFERS,
    /* mpegReferenceDmaTags[64] stands immediately ahead of gMpegInputDmaTags in bss_game.c. */
    .referenceDmaTags = (ee_u64 *)(gMpegInputDmaTags - 64),
    .prediction = MPEG_SCRATCH_PREDICTION,
    .bitWindowStale = 1,
    /* Nothing reads these addresses. */
    .unusedRegisters = {
        IPU_CMD, IPU_CTRL, IPU_BP, IPU_TOP,
        D4_TADR, D4_MADR, D4_CHCR, D4_QWC,
        D3_MADR, D3_CHCR, D3_QWC
    },
    .highestFrameNumber = -1
};

__asm__(".globl kPadRequestBusy\nkPadRequestBusy = gMpegSmallData + 0\n");
__asm__(".globl kPadRequestFailed\nkPadRequestFailed = gMpegSmallData + 8\n");
__asm__(".globl gMpegScratchBuffers\ngMpegScratchBuffers = gMpegSmallData + 16\n");
__asm__(".globl gMpegOutputImage\ngMpegOutputImage = gMpegSmallData + 20\n");
__asm__(".globl gMpegReferenceDmaTags\ngMpegReferenceDmaTags = gMpegSmallData + 24\n");
__asm__(".globl gMpegPrediction\ngMpegPrediction = gMpegSmallData + 28\n");
__asm__(".globl gMpegActiveDecoder\ngMpegActiveDecoder = gMpegSmallData + 32\n");
__asm__(".globl gMpegInputData\ngMpegInputData = gMpegSmallData + 36\n");
__asm__(".globl gMpegBitWindowStale\ngMpegBitWindowStale = gMpegSmallData + 40\n");
__asm__(".globl gMpegInputSize\ngMpegInputSize = gMpegSmallData + 92\n");
__asm__(".globl gMpegFrameCount\ngMpegFrameCount = gMpegSmallData + 96\n");
__asm__(".globl gMpegFault\ngMpegFault = gMpegSmallData + 100\n");
__asm__(".globl gMpegFrameWidth\ngMpegFrameWidth = gMpegSmallData + 104\n");
__asm__(".globl gMpegFrameHeight\ngMpegFrameHeight = gMpegSmallData + 108\n");
__asm__(".globl gMpegChromaWidth\ngMpegChromaWidth = gMpegSmallData + 112\n");
__asm__(".globl gMpegChromaHeight\ngMpegChromaHeight = gMpegSmallData + 116\n");
__asm__(".globl gMpegSecondField\ngMpegSecondField = gMpegSmallData + 120\n");
__asm__(".globl gMpegHorizontalSize\ngMpegHorizontalSize = gMpegSmallData + 124\n");
__asm__(".globl gMpegVerticalSize\ngMpegVerticalSize = gMpegSmallData + 128\n");
__asm__(".globl gMpegMbWidth\ngMpegMbWidth = gMpegSmallData + 132\n");
__asm__(".globl gMpegMbHeight\ngMpegMbHeight = gMpegSmallData + 136\n");
__asm__(".globl gMpegAspectRatioCode\ngMpegAspectRatioCode = gMpegSmallData + 140\n");
__asm__(".globl gMpegFrameRateCode\ngMpegFrameRateCode = gMpegSmallData + 144\n");
__asm__(".globl gMpegBitRateValue\ngMpegBitRateValue = gMpegSmallData + 148\n");
__asm__(".globl gMpegVbvBufferSize\ngMpegVbvBufferSize = gMpegSmallData + 152\n");
__asm__(".globl gMpegConstrainedParameters\ngMpegConstrainedParameters = gMpegSmallData + 156\n");
__asm__(".globl gMpegProfileAndLevel\ngMpegProfileAndLevel = gMpegSmallData + 160\n");
__asm__(".globl gMpegProgressiveSequence\ngMpegProgressiveSequence = gMpegSmallData + 164\n");
__asm__(".globl gMpegChromaFormat\ngMpegChromaFormat = gMpegSmallData + 168\n");
__asm__(".globl gMpegLowDelay\ngMpegLowDelay = gMpegSmallData + 172\n");
__asm__(".globl gMpegFrameRateExtensionN\ngMpegFrameRateExtensionN = gMpegSmallData + 176\n");
__asm__(".globl gMpegFrameRateExtensionD\ngMpegFrameRateExtensionD = gMpegSmallData + 180\n");
__asm__(".globl gMpegVideoFormat\ngMpegVideoFormat = gMpegSmallData + 184\n");
__asm__(".globl gMpegColorDescription\ngMpegColorDescription = gMpegSmallData + 188\n");
__asm__(".globl gMpegColorPrimaries\ngMpegColorPrimaries = gMpegSmallData + 192\n");
__asm__(".globl gMpegTransferCharacteristics\ngMpegTransferCharacteristics = gMpegSmallData + 196\n");
__asm__(".globl gMpegMatrixCoefficients\ngMpegMatrixCoefficients = gMpegSmallData + 200\n");
__asm__(".globl gMpegDisplayWidth\ngMpegDisplayWidth = gMpegSmallData + 204\n");
__asm__(".globl gMpegDisplayHeight\ngMpegDisplayHeight = gMpegSmallData + 208\n");
__asm__(".globl gMpegTemporalReference\ngMpegTemporalReference = gMpegSmallData + 212\n");
__asm__(".globl gMpegPictureCodingType\ngMpegPictureCodingType = gMpegSmallData + 216\n");
__asm__(".globl gMpegVbvDelay\ngMpegVbvDelay = gMpegSmallData + 220\n");
__asm__(".globl gMpegFullPelForward\ngMpegFullPelForward = gMpegSmallData + 224\n");
__asm__(".globl gMpegForwardFCode\ngMpegForwardFCode = gMpegSmallData + 228\n");
__asm__(".globl gMpegFullPelBackward\ngMpegFullPelBackward = gMpegSmallData + 232\n");
__asm__(".globl gMpegBackwardFCode\ngMpegBackwardFCode = gMpegSmallData + 236\n");
__asm__(".globl gMpegIntraDcPrecision\ngMpegIntraDcPrecision = gMpegSmallData + 240\n");
__asm__(".globl gMpegPictureStructure\ngMpegPictureStructure = gMpegSmallData + 244\n");
__asm__(".globl gMpegTopFieldFirst\ngMpegTopFieldFirst = gMpegSmallData + 248\n");
__asm__(".globl gMpegFramePredFrameDct\ngMpegFramePredFrameDct = gMpegSmallData + 252\n");
__asm__(".globl gMpegConcealmentMotionVectors\ngMpegConcealmentMotionVectors = gMpegSmallData + 256\n");
__asm__(".globl gMpegIntraVlcFormat\ngMpegIntraVlcFormat = gMpegSmallData + 260\n");
__asm__(".globl gMpegRepeatFirstField\ngMpegRepeatFirstField = gMpegSmallData + 264\n");
__asm__(".globl gMpegChroma420Type\ngMpegChroma420Type = gMpegSmallData + 268\n");
__asm__(".globl gMpegProgressiveFrame\ngMpegProgressiveFrame = gMpegSmallData + 272\n");
__asm__(".globl gMpegCompositeDisplay\ngMpegCompositeDisplay = gMpegSmallData + 276\n");
__asm__(".globl gMpegVAxis\ngMpegVAxis = gMpegSmallData + 280\n");
__asm__(".globl gMpegFieldSequence\ngMpegFieldSequence = gMpegSmallData + 284\n");
__asm__(".globl gMpegSubCarrier\ngMpegSubCarrier = gMpegSmallData + 288\n");
__asm__(".globl gMpegBurstAmplitude\ngMpegBurstAmplitude = gMpegSmallData + 292\n");
__asm__(".globl gMpegSubCarrierPhase\ngMpegSubCarrierPhase = gMpegSmallData + 296\n");
__asm__(".globl gMpegCopyrightFlag\ngMpegCopyrightFlag = gMpegSmallData + 300\n");
__asm__(".globl gMpegCopyrightIdentifier\ngMpegCopyrightIdentifier = gMpegSmallData + 304\n");
__asm__(".globl gMpegOriginalOrCopy\ngMpegOriginalOrCopy = gMpegSmallData + 308\n");
__asm__(".globl gMpegCopyrightNumber1\ngMpegCopyrightNumber1 = gMpegSmallData + 312\n");
__asm__(".globl gMpegCopyrightNumber2\ngMpegCopyrightNumber2 = gMpegSmallData + 316\n");
__asm__(".globl gMpegCopyrightNumber3\ngMpegCopyrightNumber3 = gMpegSmallData + 320\n");
__asm__(".globl gMpegDropFrameFlag\ngMpegDropFrameFlag = gMpegSmallData + 324\n");
__asm__(".globl gMpegTimeCodeHours\ngMpegTimeCodeHours = gMpegSmallData + 328\n");
__asm__(".globl gMpegTimeCodeMinutes\ngMpegTimeCodeMinutes = gMpegSmallData + 332\n");
__asm__(".globl gMpegTimeCodeSeconds\ngMpegTimeCodeSeconds = gMpegSmallData + 336\n");
__asm__(".globl gMpegTimeCodePictures\ngMpegTimeCodePictures = gMpegSmallData + 340\n");
__asm__(".globl gMpegClosedGop\ngMpegClosedGop = gMpegSmallData + 344\n");
__asm__(".globl gMpegBrokenLink\ngMpegBrokenLink = gMpegSmallData + 348\n");
__asm__(".globl gMpegFrameNumber\ngMpegFrameNumber = gMpegSmallData + 352\n");
__asm__(".globl gMpegMacroblockIntra\ngMpegMacroblockIntra = gMpegSmallData + 356\n");
__asm__(".globl gMpegResetDcPredictors\ngMpegResetDcPredictors = gMpegSmallData + 360\n");
__asm__(".globl gMpegQuantizerScaleCode\ngMpegQuantizerScaleCode = gMpegSmallData + 364\n");
__asm__(".globl gMpegForwardReferencePicture\ngMpegForwardReferencePicture = gMpegSmallData + 368\n");
__asm__(".globl gMpegBackwardReferencePicture\ngMpegBackwardReferencePicture = gMpegSmallData + 372\n");
__asm__(".globl gMpegCurrentPicture\ngMpegCurrentPicture = gMpegSmallData + 376\n");
__asm__(".globl gMpegBPicture\ngMpegBPicture = gMpegSmallData + 380\n");
__asm__(".globl gMpegFirstReferenceTopField\ngMpegFirstReferenceTopField = gMpegSmallData + 384\n");
__asm__(".globl gMpegSecondReferenceTopField\ngMpegSecondReferenceTopField = gMpegSmallData + 388\n");
__asm__(".globl gMpegCurrentTopField\ngMpegCurrentTopField = gMpegSmallData + 392\n");
__asm__(".globl gMpegBTopField\ngMpegBTopField = gMpegSmallData + 396\n");
__asm__(".globl gMpegFirstReferenceBottomField\ngMpegFirstReferenceBottomField = gMpegSmallData + 400\n");
__asm__(".globl gMpegSecondReferenceBottomField\ngMpegSecondReferenceBottomField = gMpegSmallData + 404\n");
__asm__(".globl gMpegCurrentBottomField\ngMpegCurrentBottomField = gMpegSmallData + 408\n");
__asm__(".globl gMpegBBottomField\ngMpegBBottomField = gMpegSmallData + 412\n");
__asm__(".globl gMpegNeverRead\ngMpegNeverRead = gMpegSmallData + 416\n");
__asm__(".globl gMpegPictureWritten\ngMpegPictureWritten = gMpegSmallData + 420\n");
__asm__(".globl gMpegPicturePts\ngMpegPicturePts = gMpegSmallData + 424\n");
__asm__(".globl gMpegPictureDts\ngMpegPictureDts = gMpegSmallData + 432\n");
__asm__(".globl gMpegBitWindow\ngMpegBitWindow = gMpegSmallData + 440\n");
__asm__(".globl gMpegCachedBits\ngMpegCachedBits = gMpegSmallData + 444\n");
__asm__(".globl gMpegLoadIntraMatrix\ngMpegLoadIntraMatrix = gMpegSmallData + 448\n");
__asm__(".globl gMpegLoadNonIntraMatrix\ngMpegLoadNonIntraMatrix = gMpegSmallData + 452\n");
__asm__(".globl gMpegIsMpeg2\ngMpegIsMpeg2 = gMpegSmallData + 464\n");
__asm__(".globl gMpegQuantizerScaleType\ngMpegQuantizerScaleType = gMpegSmallData + 468\n");
__asm__(".globl gMpegAlternateScan\ngMpegAlternateScan = gMpegSmallData + 472\n");
__asm__(".globl gMpegIntraSlice\ngMpegIntraSlice = gMpegSmallData + 480\n");
__asm__(".globl gMpegFrameNumberBase\ngMpegFrameNumberBase = gMpegSmallData + 484\n");
__asm__(".globl gMpegHighestFrameNumber\ngMpegHighestFrameNumber = gMpegSmallData + 488\n");
__asm__(".globl gMpegTemporalReferenceReset\ngMpegTemporalReferenceReset = gMpegSmallData + 492\n");
__asm__(".globl gMpegTemporalReferenceWrapped\ngMpegTemporalReferenceWrapped = gMpegSmallData + 496\n");
__asm__(".globl gMpegPreviousTemporalReference\ngMpegPreviousTemporalReference = gMpegSmallData + 500\n");
__asm__(".globl gMpegCscHandlerError\ngMpegCscHandlerError = gMpegSmallData + 504\n");
