#include "mpeg_decode.h"

/* The identifier of a stream is the stream_id of its packets, and for private streams also the
   four bytes that their data begins with. */
#define PROGRAM_STREAM_MAP          (0xbcUL << 32)
#define PRIVATE_STREAM_1            (0xbdUL << 32)
#define PADDING_STREAM              (0xbeUL << 32)
#define PRIVATE_STREAM_2            (0xbfUL << 32)
#define AUDIO_STREAM                (0xc0UL << 32)
#define VIDEO_STREAM                (0xe0UL << 32)
#define ECM_STREAM                  (0xf0UL << 32)
#define EMM_STREAM                  (0xf1UL << 32)
#define DSMCC_STREAM                (0xf2UL << 32)
#define H222_1_TYPE_E_STREAM        (0xf8UL << 32)
#define PROGRAM_STREAM_DIRECTORY    (0xffUL << 32)

/* The first of those four bytes in the streams of a DVD, and in those of Sony's tools. */
#define PRIVATE_SUBPICTURE          (PRIVATE_STREAM_1 | 0x20000000)
#define PRIVATE_AC3                 (PRIVATE_STREAM_1 | 0x80000000UL)
#define PRIVATE_DTS                 (PRIVATE_STREAM_1 | 0x88000000UL)
#define PRIVATE_SDDS                (PRIVATE_STREAM_1 | 0x90000000UL)
#define PRIVATE_LPCM                (PRIVATE_STREAM_1 | 0xa0000000UL)
#define PRIVATE_OTHER               (PRIVATE_STREAM_1 | 0xff000000UL)

struct MpegPackHeader {
    unsigned int scrExtension;
    unsigned int scrLow, scrHigh;       /* system_clock_reference_base */
    int hasSystemHeader;
    int unused16[2];
};

struct MpegPesHeader {
    unsigned long id;
    int length, scrambling;
    long pts, dts;
    int dataStart, dataLength, start;   /* start and dataStart count bits */
    int unused44[3];
};

struct MpegPacketHeaders {
    struct MpegPackHeader pack;
    struct MpegPesHeader pes;
};

int _pack_header(MpegBitStream *stream, struct MpegPackHeader *pack);
int _system_header(MpegBitStream *stream, struct MpegPackHeader *pack);
int _PES_packet(MpegBitStream *bits, struct MpegPesHeader *pes);
ee_u64 _type2id(unsigned int type, int channel);
void _alalcInit(MpegWorkArea *area, unsigned int base, unsigned int size);
int _getpic(sceMpeg *mp, unsigned char *image, int mbcount);
int _decodeOrSkip(sceMpeg *mp, int count, int limit, int mbcount);
int _sceMpegFlush(sceMpeg *mp);
void _initSeqAgain(void);
void _lastFrame(int frame);
void _clearOnce(void);
void _clearEach(void);

ee_u64 _type2id(unsigned int type, int channel)
{
    ee_u64 code = 0;
    int shift = 0;
    if (type < MPEG_STREAM_TYPE_COUNT) {
        switch (gMpegStreamCodeTable[type].mask) {
        case MPEG_STREAM_MASK_FULL:
            shift = 0;
            break;
        case MPEG_STREAM_MASK_SUBSTREAM:
            shift = 24;
            break;
        case MPEG_STREAM_MASK_STREAM_ID:
            shift = 32;
            break;
        }
        code = gMpegStreamCodeTable[type].id | ((ee_u64)channel << shift);
    }
    return code;
}

/* Finds the type and the channel of a stream by the identifier of one of its packets. */
int _id2type(int *type, int *channel, ee_u64 code)
{
    int found = 0;
    unsigned int i;

    for (i = 0; i < MPEG_STREAM_TYPE_COUNT && !found; ++i) {
        ee_u64 id;
        ee_u64 mask = gMpegStreamCodeTable[i].mask;
        ee_u64 bits, key;

        switch (mask) {
        case MPEG_STREAM_MASK_FULL:
            key = code & 0xffffff0000UL;
            if (key == gMpegStreamCodeTable[i].id) {
                *type = i;
                *channel = code & 0xffff;
                found = 1;
            }
            break;
        case MPEG_STREAM_MASK_SUBSTREAM:
            id = gMpegStreamCodeTable[i].id;
            switch (id) {
            case PRIVATE_SUBPICTURE:
                key = code & 0xffe0000000UL;
                bits = 31;
                break;
            case PRIVATE_AC3:
            case PRIVATE_DTS:
            case PRIVATE_SDDS:
            case PRIVATE_LPCM:
                key = code & 0xfff8000000UL;
                bits = 7;
                break;
            default:
                key = code & MPEG_STREAM_MASK_SUBSTREAM;
                bits = 0;
                break;
            }
            if (key == id) {
                *type = i;
                *channel = (code >> 24) & bits;
                found = 1;
            }
            break;
        case MPEG_STREAM_MASK_STREAM_ID:
            id = gMpegStreamCodeTable[i].id;
            if (id == VIDEO_STREAM) {
                key = code & 0xf000000000UL;
                bits = 15;
            } else if (id == AUDIO_STREAM) {
                key = code & 0xe000000000UL;
                bits = 31;
            } else {
                key = code & mask;
                bits = 0;
            }
            if (key == id) {
                *type = i;
                *channel = (code >> 32) & bits;
                found = 1;
            }
            break;
        }
    }
    return found;
}

#define DESCRIBE_PACKET(data, bits, pes) \
    ((data).type = sceMpegCbStr, \
     (data).header = (unsigned char *)_sysbitPtr(bits, (pes).start), \
     (data).data = (unsigned char *)_sysbitPtr(bits, (pes).dataStart), \
     (data).len = (pes).dataLength, \
     (data).pts = (pes).pts, \
     (data).dts = (pes).dts)

/* Splits a program stream and passes each packet to the callback of its stream. Returns the
   number of bytes up to the last packet that a callback took. */
int sceMpegDemuxPssRing(sceMpeg *mp, unsigned char *src, int size, unsigned char *base,
                        int capacity)
{
    MpegBitStream input, *bits;
    struct MpegPacketHeaders headers, *packet = &headers;
    sceMpegCbDataStr data;
    MpegDecoder *state = mp->sys;
    MpegStream *stream;
    sceMpegCallback fallback = 0;
    void *arg;
    int result = 1, used;

    _sysbitInit(&input, src, base, capacity);
    bits = &input;
    arg = 0;
    used = 0;
    for (stream = state->streams; !fallback && stream; stream = stream->next) {
        if (stream->id == PRIVATE_OTHER) {
            fallback = stream->callback;
            arg = stream->arg;
        }
    }

    do {
        if (_sysbitNext(bits, 32) == MPEG_PACK_START_CODE)
            _pack_header(bits, &packet->pack);
        while (_sysbitNext(bits, 24) == 1 &&
               _sysbitNext(bits, 32) != MPEG_PACK_START_CODE &&
               _sysbitNext(bits, 32) != MPEG_PROGRAM_END_CODE &&
               bits->position < (size << 3) && result) {
            _PES_packet(bits, &packet->pes);
            if (bits->position <= (size << 3)) {
                for (stream = state->streams; stream; stream = stream->next) {
                    if (stream->id == (packet->pes.id & stream->mask)) {
                        DESCRIBE_PACKET(data, bits, packet->pes);
                        result = stream->callback(mp, (sceMpegCbData *)&data, stream->arg);
                        break;
                    }
                }
                if (!stream && fallback) {
                    DESCRIBE_PACKET(data, bits, packet->pes);
                    result = fallback(mp, (sceMpegCbData *)&data, arg);
                }
                if (result)
                    used = bits->position >> 3;
            }
        }
        if (bits->position > (size << 3))
            return used;
    } while (_sysbitNext(bits, 32) == MPEG_PACK_START_CODE);
    return used;
}

int sceMpegDemuxPss(sceMpeg *mp, unsigned char *pss, int size)
{
    return sceMpegDemuxPssRing(mp, pss, size, 0, -1);
}

sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int channel,
                                      sceMpegCallback callback, void *arg)
{
    MpegDecoder *state = mp->sys;
    sceMpegCallback previous = 0;
    ee_u64 id = _type2id(type, channel);
    MpegStream **link = &state->streams;

    while (*link) {
        if (id == (*link)->id) {
            previous = (*link)->callback;
            break;
        }
        link = &(*link)->next;
    }
    if (!*link) {
        state->streamCount++;
        *link = (MpegStream *)_alalcAlloc(&state->area, sizeof(MpegStream), 8);
        (*link)->next = 0;
    }
    (*link)->id = id;
    (*link)->mask = gMpegStreamCodeTable[type].mask;
    (*link)->callback = callback;
    (*link)->arg = arg;
    return previous;
}

int _pack_header(MpegBitStream *stream, struct MpegPackHeader *pack)
{
    unsigned int high, middle, low, stuffing, i = 0;

    _sysbitGet(stream, 34);             /* pack_start_code, '01' */
    high = _sysbitGet(stream, 3);
    _sysbitMarker(stream);
    middle = _sysbitGet(stream, 15);
    _sysbitMarker(stream);
    low = _sysbitGet(stream, 15);
    _sysbitMarker(stream);
    pack->scrExtension = _sysbitGet(stream, 9);
    _sysbitGet(stream, 30);             /* marker bits, program_mux_rate, reserved */
    stuffing = _sysbitGet(stream, 3);
    pack->scrHigh = (high >> 2) & 1;
    pack->scrLow = (high << 30) | (middle << 15) | low;
    while (i < stuffing) {
        _sysbitGet(stream, 8);
        ++i;
    }
    if (_sysbitNext(stream, 32) == MPEG_SYSTEM_HEADER_START_CODE) {
        pack->hasSystemHeader = 1;
        _system_header(stream, pack);
    } else {
        pack->hasSystemHeader = 0;
    }
    return 1;
}

int _system_header(MpegBitStream *stream, struct MpegPackHeader *pack)
{
    _sysbitGet(stream, 56);
    _sysbitGet(stream, 40);
    while (_sysbitNext(stream, 1) == 1)
        _sysbitGet(stream, 24);
    return 1;
}

/* A time stamp has 33 bits, in three parts that end with a marker bit. */
#define READ_TIMESTAMP(destination) do { \
        unsigned int high, middle, low, word; \
        _sysbitGet(bits, 4); \
        high = _sysbitGet(bits, 3); \
        _sysbitMarker(bits); \
        middle = _sysbitGet(bits, 15); \
        _sysbitMarker(bits); \
        low = _sysbitGet(bits, 15); \
        _sysbitMarker(bits); \
        word = (high << 30) | (middle << 15) | low; \
        (destination) = ((unsigned long)((high >> 2) & 1) << 32) | word; \
    } while (0)

int _PES_packet(MpegBitStream *bits, struct MpegPesHeader *pes)
{
    pes->start = bits->position;
    _sysbitGet(bits, 24);
    pes->id = (unsigned long)_sysbitGet(bits, 8) << 32;
    pes->length = _sysbitGet(bits, 16);
    pes->dts = -1;
    pes->pts = -1;

    if (pes->id != PROGRAM_STREAM_MAP && pes->id != PADDING_STREAM &&
        pes->id != PRIVATE_STREAM_2 && pes->id != ECM_STREAM &&
        pes->id != EMM_STREAM && pes->id != PROGRAM_STREAM_DIRECTORY &&
        pes->id != DSMCC_STREAM && pes->id != H222_1_TYPE_E_STREAM) {
        unsigned int timestamps, escr, flags, extension;
        int start, headerLength, stuffing, remaining;
        long used;

        _sysbitGet(bits, 2);
        pes->scrambling = _sysbitGet(bits, 2);
        _sysbitGet(bits, 4);
        timestamps = _sysbitGet(bits, 2);
        escr = _sysbitGet(bits, 1);
        flags = _sysbitGet(bits, 4);
        extension = _sysbitGet(bits, 1);
        headerLength = _sysbitGet(bits, 8);
        start = bits->position;
        if (timestamps & 2)
            READ_TIMESTAMP(pes->pts);
        if (timestamps == 3)
            READ_TIMESTAMP(pes->dts);
        if (escr == 1)
            _sysbitGet(bits, 48);
        if (flags)
            _sysbitGet(bits, gMpegPesFlagBitCounts[flags]);
        if (extension == 1) {
            unsigned int privateData, packHeader, sequence, pstd, secondaryExtension;

            privateData = _sysbitGet(bits, 1);
            packHeader = _sysbitGet(bits, 1);
            sequence = _sysbitGet(bits, 1);
            pstd = _sysbitGet(bits, 1);
            _sysbitGet(bits, 3);
            secondaryExtension = _sysbitGet(bits, 1);
            if (privateData == 1) {
                _sysbitGet(bits, 48);
                _sysbitGet(bits, 48);
                _sysbitGet(bits, 32);
            }
            if (packHeader == 1) {
                _Error("pack_header_field_flag needs to be '0' in PS\n"); /* Pack headers are invalid in PS. */
                return 0;
            }
            if (sequence == 1)
                _sysbitGet(bits, 16);
            if (pstd == 1)
                _sysbitGet(bits, 16);
            if (secondaryExtension == 1) {
                unsigned int length, i;

                _sysbitMarker(bits);
                length = _sysbitGet(bits, 7);
                for (i = 0; i < length; i++)
                    _sysbitGet(bits, 8);
            }
        }

        used = bits->position - start;
        stuffing = headerLength - (int)(used >> 3);
        if (stuffing)
            _sysbitJump(bits, stuffing);
        remaining = pes->length - headerLength - 3;
        pes->dataLength = remaining;
        pes->dataStart = bits->position;
        if (pes->id == PRIVATE_STREAM_1) {
            pes->id |= _sysbitGet(bits, 32);
            remaining -= 4;
        }
        if (remaining)
            _sysbitJump(bits, remaining);
    } else if (pes->id == PROGRAM_STREAM_MAP || pes->id == PRIVATE_STREAM_2 ||
               pes->id == ECM_STREAM || pes->id == EMM_STREAM ||
               pes->id == PROGRAM_STREAM_DIRECTORY || pes->id == DSMCC_STREAM ||
               pes->id == H222_1_TYPE_E_STREAM) {
        int remaining = pes->length;

        if (pes->id == PRIVATE_STREAM_2) {
            pes->id |= _sysbitGet(bits, 32);
            remaining -= 4;
        }
        if (remaining)
            _sysbitJump(bits, remaining);
    } else if (pes->id == PADDING_STREAM) {
        if (pes->length)
            _sysbitJump(bits, pes->length);
    }
    return 1;
}

#undef READ_TIMESTAMP

int sceMpegInit(void)
{
    DPUT_D3_QWC(0);
    DPUT_D3_CHCR(DGET_D3_CHCR() & ~D_CHCR_STR_M);
    DPUT_D4_QWC(0);
    DPUT_D4_CHCR(DGET_D4_CHCR() & ~D_CHCR_STR_M);
    sceIpuInit();
}

int sceMpegCreate(sceMpeg *mp, unsigned char *work, int size)
{
    MpegDecoder *state = (MpegDecoder *)(((unsigned int)work + 3) >> 2 << 2);

    size -= (unsigned char *)state - work;
    if (size >= sizeof(*state)) {
        mp->sys = state;
        _alalcInit(&state->area, (unsigned int)(state + 1), size - sizeof(*state));
        mp->width = 0;
        mp->height = 0;
        mp->frameCount = 0;
        mp->pts = -1;
        mp->dts = -1;
        mp->pts2nd = -1;
        mp->dts2nd = -1;
        mp->flags = 0;
        mp->flags2nd = 0;
        state->handlers[sceMpegCbStopDMA].callback = (sceMpegCallback)_defStopDMA;
        state->handlers[sceMpegCbRestartDMA].callback = (sceMpegCallback)_defRestartDMA;
        state->lastPts = -1;
        state->centerHorizontal[0] = 0;
        state->centerHorizontal[1] = 0;
        state->centerHorizontal[2] = 0;
        state->centerVertical[0] = 0;
        state->centerVertical[1] = 0;
        state->centerVertical[2] = 0;
        state->displayWidth = 0;
        state->displayHeight = 0;
        state->handlers[sceMpegCbError].callback = 0;
        state->handlers[sceMpegCbNodata].callback = 0;
        state->handlers[sceMpegCbBackground].callback = 0;
        state->handlers[sceMpegCbTimeStamp].callback = 0;
        state->handlers[sceMpegCbStr].callback = 0;
        state->streams = 0;
        state->streamCount = 0;
        state->buffers[0] = 0;
        state->buffers[1] = 0;
        state->buffers[2] = 0;
        state->ptsGapSet = 0;
        state->ptsGap = 0;
        state->lastFieldCount = 0;
        state->ptsRounding = 0;
        state->frameBase = 0;
        state->ni = -1;
        state->rgb = 1;
        state->np = -1;
        state->nb = -1;
        gMpegActiveDecoder = mp;
        _clearOnce();
        /* The result is what sceMpegReset leaves behind: neither of them returns a value. */
        sceMpegReset(mp);
    } else {
        _Error("The size of work area is too small");
        return 0;
    }
}

int sceMpegDelete(sceMpeg *mp)
{
    return 1;
}

int sceMpegAddBs(sceMpeg *mp, u_long128 *data, int size)
{
    size = (size + 4 + 15) / 16 * 16;
    gMpegInputData = (unsigned char *)data;
    gMpegInputSize = size;
    _sendDataToIPU((unsigned char *)data, size);
}

int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *image, int mbcount)
{
    MpegDecoder *state = mp->sys;

    state->rgb = 1;
    return _getpic(mp, (unsigned char *)image, mbcount);
}

int sceMpegGetPictureRAW8(sceMpeg *mp, sceIpuRAW8 *image, int mbcount)
{
    MpegDecoder *state = mp->sys;

    state->rgb = 0;
    return _getpic(mp, (unsigned char *)image, mbcount);
}

void sceMpegSetDecodeMode(sceMpeg *mp, int ni, int np, int nb)
{
    MpegDecoder *state = mp->sys;

    state->ni = ni;
    state->np = np;
    state->nb = nb;
}

void sceMpegGetDecodeMode(sceMpeg *mp, int *ni, int *np, int *nb)
{
    MpegDecoder *state = mp->sys;

    *ni = state->ni;
    *np = state->np;
    *nb = state->nb;
}

int sceMpegIsEnd(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;

    return state->end;
}

int sceMpegIsRefBuffEmpty(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;

    return state->refCount == 0;
}

int sceMpegReset(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;

    state->end = 0;
    state->refCount = 0;
    state->initialized = 0;
    mp->frameCount = 0;
    state->lastPts = -1;
    state->frameBase = 0;
    _clearEach();
    gMpegFrameCount = 0;
    _initSeqAgain();
}

unsigned int sceMpegClearRefBuff(void)
{
    gMpegForwardReferencePicture->ready = 0;
    gMpegFirstReferenceTopField->ready = 0;
    gMpegFirstReferenceBottomField->ready = 0;
    gMpegBackwardReferencePicture->ready = 0;
    gMpegSecondReferenceTopField->ready = 0;
    gMpegSecondReferenceBottomField->ready = 0;
    return 1;
}

sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type,
                                   sceMpegCallback callback, void *arg)
{
    MpegDecoder *state = mp->sys;
    sceMpegCallback old;

    state->handlers[type].arg = arg;
    old = state->handlers[type].callback;
    state->handlers[type].callback = callback;
    return old;
}

int _dispatchMpegCallback(sceMpeg *mp, sceMpegCbData *data)
{
    MpegDecoder *state;
    int result = 0;

    if (mp && (state = mp->sys)) {
        sceMpegCallback callback = state->handlers[data->type].callback;
        if (callback)
            result = callback(mp, data, state->handlers[data->type].arg);
    }
    return result;
}

int _dispatchMpegCbNodata(sceMpeg *mp)
{
    sceMpegCbData data;

    data.type = sceMpegCbNodata;
    return _dispatchMpegCallback(mp, &data);
}

void sceMpegSetDefaultPtsGap(sceMpeg *mp, long value)
{
    MpegDecoder *state = mp->sys;

    state->ptsGapSet = 1;
    state->ptsGap = value;
}

void sceMpegResetDefaultPtsGap(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;

    state->ptsGapSet = 0;
    state->ptsGap = 0;
}

void sceMpegSetImageBuff(void *image)
{
    gMpegOutputImage = (unsigned char *)image;
}

int sceMpegDispWidth(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;

    return state->displayWidth;
}

int sceMpegDispHeight(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;

    return state->displayHeight;
}

int *sceMpegDispCenterOffX(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;

    return state->centerHorizontal;
}

/* The original routine returns the horizontal offsets here as well. */
int *sceMpegDispCenterOffY(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;

    return state->centerHorizontal;
}

void _alalcInit(MpegWorkArea *area, unsigned int base, unsigned int size)
{
    area->base = base;
    area->size = size;
    area->cursor = base;
    area->mark = base;
}

void _alalcFree(MpegWorkArea *area)
{
    area->cursor = area->mark;
}

unsigned char *_alalcAlloc(MpegWorkArea *area, unsigned int size, unsigned int align)
{
    unsigned int start = (area->cursor + align - 1) / align * align;

    if (start + size <= area->base + area->size) {
        area->cursor = start + size;
        return (unsigned char *)start;
    }
    _Error("work area size is too small");
    return 0;
}

unsigned int _alalcRest(MpegWorkArea *area)
{
    return area->base + area->size - area->cursor;
}

/* Decodes until a picture has been written to the image. */
int _getpic(sceMpeg *mp, unsigned char *image, int mbcount)
{
    MpegDecoder *state = mp->sys;
    char message[256];

    state->end = 0;
    if ((unsigned int)image & 63) {
        sprintf(message, "image buffer needs to be aligned to 64byte boundary(0x%08x)",
                (unsigned int)image);
        _Error(message);
        return -1;
    }
    gMpegOutputImage = (unsigned char *)EE_UNCACHED(image);
    gMpegPictureWritten = 0;
    do {
        switch (_nextHeader()) {
        case MPEG_SEQUENCE_END:
            _sceMpegFlush(mp);
            state->end = 1;
            break;
        case MPEG_I_PICTURE:
            state->pictureCounts[0] = state->pictureCounts[1] = state->pictureCounts[2] = 0;
            _decodeOrSkip(mp, state->pictureCounts[0], state->ni, mbcount);
            state->pictureCounts[0]++;
            break;
        case MPEG_P_PICTURE:
            _decodeOrSkip(mp, state->pictureCounts[1], state->np, mbcount);
            state->pictureCounts[1]++;
            break;
        case MPEG_B_PICTURE:
        case MPEG_D_PICTURE:
            _decodeOrSkip(mp, state->pictureCounts[2], state->nb, mbcount);
            state->pictureCounts[2]++;
            break;
        }
    } while (!gMpegPictureWritten);
    return 1;
}

int _decodeOrSkip(sceMpeg *mp, int count, int limit, int mbcount)
{
    MpegDecoder *state = mp->sys;
    int result;
    char message[256];

    if (limit == -1 || count < limit) {
        if (!state->initialized) {
            _initSeq(mp);
            mp->width = gMpegFrameWidth;
            mp->height = gMpegFrameHeight;
            mp->frameCount = 0;
            if (mbcount < (mp->width * mp->height >> 8)) {
                sprintf(message, "Too small buffer size for %dx%d picture\n",
                        mp->width, mp->height);
                _Error(message);
                return -1;
            }
            state->initialized = 1;
        }
        result = _updateRefImage();
        result = result && _decPicture(gMpegFrameCount, state->refCount);
    } else {
        result = _updateRefImage();
        _dispatchMpegCbNodata(mp);
    }
    _outputFrame(gMpegFrameCount, state->refCount);
    if (gMpegPictureStructure != MPEG_FRAME_PICTURE)
        gMpegSecondField = !gMpegSecondField;
    mp->frameCount = gMpegFrameCount - state->frameBase;
    if (!gMpegSecondField) {
        gMpegFrameCount++;
        state->refCount++;
    }
    return result;
}

int _sceMpegFlush(sceMpeg *mp)
{
    MpegDecoder *state = mp->sys;
    int result = 0;

    if (state->refCount && state->initialized) {
        _lastFrame(gMpegFrameCount);
        mp->frameCount = gMpegFrameCount - state->frameBase;
        state->refCount = 0;
        result = 1;
    }
    return result;
}

void _initSeqAgain(void)
{
    gMpegIsMpeg2 = 0;
    _ipuSetMPEG1(1);
}

void _lastFrame(int frame)
{
    if (gMpegSecondField)
        _Error("last frame incomplete, not stored");
    else if (gMpegPictureStructure == MPEG_FRAME_PICTURE)
        _dispRefImage(gMpegBackwardReferencePicture, frame - 1);
    else
        _dispRefImageField(gMpegSecondReferenceTopField, gMpegSecondReferenceBottomField,
                           frame - 1);
}

void _clearOnce(void)
{
    gMpegNeverRead = -1;
    _ipuSetMPEG1(1);
    gMpegMacroblockQueue.block[0].references = gMpegScratchBuffers[0].references;
    gMpegMacroblockQueue.block[0].samples = gMpegScratchBuffers[0].samples;
    gMpegMacroblockQueue.block[1].references = gMpegScratchBuffers[1].references;
    gMpegMacroblockQueue.block[1].samples = gMpegScratchBuffers[1].samples;
    gMpegMacroblockQueue.current = 0;
}

void _clearEach(void)
{
    gMpegMacroblockIntra = 1;
    gMpegBitWindowStale = 1;
    gMpegResetDcPredictors = 0;
    DPUT_D3_CHCR(0);
    DPUT_D4_CHCR(0);
    DPUT_D9_CHCR(0);
    DPUT_D3_QWC(0);
    DPUT_D4_QWC(0);
    DPUT_D9_QWC(0);
    sceIpuReset();
    sceIpuSync(0, 0);
}

/* The five bytes behind the start code prefix: stream_id, then for a private stream the
   identifier in its data. */
MpegStreamCode gMpegStreamCodeTable[MPEG_STREAM_TYPE_COUNT] = {
    { 0xe000000000UL, 0xff00000000UL },     /* video, MPEG */
    { 0xbdffc00000UL, 0xffffffffffUL },     /* video, IPU */
    { 0xbdffa00000UL, 0xffffffffffUL },     /* audio, PCM */
    { 0xbdffa10000UL, 0xffffffffffUL },     /* audio, ADPCM */
    { 0xbdff900000UL, 0xffffffffffUL },     /* data */
    { 0xc000000000UL, 0xff00000000UL },     /* audio, MPEG */
    { 0xbd80000000UL, 0xffff000000UL },     /* audio, AC-3 */
    { 0xbda0000000UL, 0xffff000000UL },     /* audio, linear PCM */
    { 0xbd88000000UL, 0xffff000000UL },     /* audio, DTS */
    { 0xbd90000000UL, 0xffff000000UL }      /* audio, SDDS */
};
unsigned char gMpegPesFlagBitCounts[16] = {
    0, 16, 8, 24, 8, 24, 16, 32, 24, 40, 32, 48, 32, 48, 40, 56
};
char gMpegVersion[16] = "PsIIlibmpeg 14";
MpegRefImage gMpegRefImage0 = { 0 };
MpegRefImage gMpegRefImage1 = { 0 };
MpegRefImage gMpegRefImage2 = { 0 };
MpegRefImage gMpegTopRefImage0 = { 0 };
MpegRefImage gMpegTopRefImage1 = { 0 };
MpegRefImage gMpegTopRefImage2 = { 0 };
MpegRefImage gMpegBottomRefImage0 = { 0 };
MpegRefImage gMpegBottomRefImage1 = { 0 };
MpegRefImage gMpegBottomRefImage2 = { 0 };
