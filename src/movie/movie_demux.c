#include <librspu2.h>
#include <eekernel.h>
#include <sif.h>
#include <sifdev.h>
#include <libmpeg.h>
#include "c_library.h"
#include "ee_hw_regs.h"
#include "spu2_remote.h"
/* Moves MPEG video and PCM payloads between the read, decoder, and audio rings. */
#include "movie_decoder.h"

/* Copies a wrapped video payload into the decoder input ring and records its timestamps. */
int videoCallback(sceMpeg *mp, sceMpegCbDataStr *stream, ReadBuf *buf)
{
    unsigned char *dest0;
    int destinationLen0;
    unsigned char *dest1;
    int destinationLen1;
    unsigned char *start = stream->data;
    unsigned char *second = buf->data;
    unsigned int first = second + buf->size - start;
    int rest, copied;

    if (first > stream->len)
        first = stream->len;
    rest = stream->len - first;
retry:
    videoDecBeginPut(&g_mpegVideoDec, &dest0, &destinationLen0, &dest1, &destinationLen1);
    /* Write through the uncached alias; timestamps use the original buffer address. */
    copied = copy2area((unsigned char *)EE_UNCACHED(dest0), destinationLen0,
                       (unsigned char *)EE_UNCACHED(dest1), destinationLen1, start, first, second, rest);
    if (!copied && !g_movieForeground) {
        SleepThread();
        goto retry;
    }
    if (copied > 0 && !videoDecPutTs(&g_mpegVideoDec, stream->pts, stream->dts, dest0, copied))
        printf("pts buffer overflow\n");
    videoDecEndPut(&g_mpegVideoDec, copied);
    return copied > 0;
}

/* Copies a wrapped PCM payload after its four-byte stream header into the audio ring. */
int pcmCallback(sceMpeg *mp, sceMpegCbDataStr *stream, ReadBuf *buf)
{
    unsigned char *dest0;
    int destinationLen0;
    unsigned char *dest1;
    int destinationLen1;
    unsigned char *start, *second, *end;
    int length, size, first, rest, copied;

retry:
    /* The four-byte audio header can straddle the end of the read buffer. */
    length = stream->len - 4;
    start = stream->data + 4;
    end = buf->data + buf->size;
    if (start >= end)
        start -= buf->size;

    size = end - buf->data;
    first = size - (start - buf->data);
    if (first > length)
        first = length;
    second = end - size;
    rest = length - first;

    audioDecBeginPut(&g_mpegAudioDec, &dest0, &destinationLen0, &dest1, &destinationLen1);
    copied = copy2area(dest0, destinationLen0, dest1, destinationLen1, start, first, second, rest);
    if (!copied && !g_movieForeground) {
        SleepThread();
        goto retry;
    }
    audioDecEndPut(&g_mpegAudioDec, copied);
    return length > 0;
}

/* Copies a two-segment source into a two-segment destination without splitting data incorrectly. */
int copy2area(unsigned char *dest0, int destinationLen0, unsigned char *dest1, int destinationLen1,
              unsigned char *src0, int srcLen0, unsigned char *src1, int srcLen1)
{
    if (destinationLen0 + destinationLen1 < srcLen0 + srcLen1)
        return 0;
    if (destinationLen0 <= srcLen0) {
        memcpy(dest0, src0, destinationLen0);
        memcpy(dest1, src0 + destinationLen0, srcLen0 - destinationLen0);
        memcpy(dest1 + srcLen0 - destinationLen0, src1, srcLen1);
    } else if (destinationLen0 - srcLen0 <= srcLen1) {
        memcpy(dest0, src0, srcLen0);
        memcpy(dest0 + srcLen0, src1, destinationLen0 - srcLen0);
        memcpy(dest1, src1 + destinationLen0 - srcLen0, srcLen1 - (destinationLen0 - srcLen0));
    } else {
        memcpy(dest0, src0, srcLen0);
        memcpy(dest0 + srcLen0, src1, srcLen1);
    }
    return srcLen0 + srcLen1;
}

/* Initializes the disc-read ring. */
void readBufCreate(ReadBuf *buf)
{
    readBufReset(buf);
}

/* Resets the read ring's capacity and producer/consumer count. */
void readBufReset(ReadBuf *buf)
{
    buf->size = sizeof(buf->data);
    buf->count = buf->put = 0;
}

/* Retains no separate allocation for the embedded read ring. */
void readBufDelete(ReadBuf *buf)
{
}

/* Returns the free tail span available to the disc reader. */
int readBufBeginPut(ReadBuf *buf, unsigned char **dest)
{
    int freeBytes = buf->size - buf->count;
    if (freeBytes)
        *dest = buf->data + buf->put;
    return freeBytes;
}

/* Commits bytes written at the read ring's producer position. */
void readBufEndPut(ReadBuf *buf, int size)
{
    int freeBytes = buf->size - buf->count;
    if (size < freeBytes)
        freeBytes = size;
    buf->put = (buf->put + freeBytes) % buf->size;
    buf->count += freeBytes;
}

/* Returns the readable head span available to the demultiplexer. */
int readBufBeginGet(ReadBuf *buf, unsigned char **src)
{
    if (buf->count)
        *src = buf->data + ((buf->put - buf->count + buf->size) % buf->size);
    return buf->count;
}

/* Consumes bytes from the read ring and returns the bounded count. */
int readBufEndGet(ReadBuf *buf, int size)
{
    int consumed = size < buf->count ? size : buf->count;
    buf->count -= consumed;
    return consumed;
}

/* Initializes the EE audio ring and allocates its IOP DMA ring. */
int audioDecCreate(AudioDec *dec, unsigned char *data, int size, int iopSize)
{
    dec->state = AUDIO_HEADER;
    dec->headerCount = 0;
    dec->put = 0;
    dec->count = 0;
    dec->total = 0;
    dec->iopTotal = 0;
    dec->iopPut = 0;
    dec->data = data;
    dec->size = size;
    dec->iopSize = iopSize;
    dec->iopBase = (int)sceSifAllocIopHeap(iopSize);
    if (!dec->iopBase) {
        if (g_audioDecVerbosity)
            printf("Cannot allocate IOP memory\n");
        return 0;
    }
    if (g_audioDecVerbosity)
        printf("Allocate IOP memory 0x%08x\n", dec->iopBase);
    return 1;
}

/* Silences both SPU2 cores and resets the audio decoder rings. */
void audioDecReset(AudioDec *dec)
{
    SpuCommonAttr attr;
    int core;

    for (core = 0; core < 2; core++) {
        sceSpu2Remote(1, rSpuSetCore, core);
        attr.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
        attr.mvol.right = attr.mvol.left = 0;
        sceSpu2Remote(1, rSpuSetCommonAttr, &attr);
    }
    sceSpu2Remote(1, rSpuAutoDMAStop);
    dec->state = AUDIO_HEADER;
    dec->headerCount = 0;
    dec->put = 0;
    dec->count = 0;
    dec->total = 0;
    dec->iopTotal = 0;
    dec->iopPut = 0;
}

/* Releases the audio decoder's IOP ring allocation. */
int audioDecDelete(AudioDec *dec)
{
    if (g_audioDecVerbosity)
        printf("free IOP heap for audio decoder 0x%08x\n", dec->iopBase);
    sceSifFreeIopHeap((void *)dec->iopBase);
    return 1;
}

/* Returns the writable header or ring spans for incoming PCM data. */
void audioDecBeginPut(AudioDec *dec, unsigned char **dest0, int *len0, unsigned char **dest1,
                      int *len1)
{
    int freeBytes;

    if (dec->state == AUDIO_HEADER) {
        *dest0 = (unsigned char *)&dec->header + dec->headerCount;
        *len0 = sizeof(dec->header) - dec->headerCount;
        *dest1 = dec->data;
        *len1 = dec->size;
        return;
    }
    freeBytes = dec->size - dec->count;
    if (freeBytes <= dec->size - dec->put) {
        *dest0 = dec->data + dec->put;
        *len0 = freeBytes;
        *dest1 = 0;
        *len1 = 0;
    } else {
        *dest0 = dec->data + dec->put;
        *len0 = dec->size - dec->put;
        *dest1 = dec->data;
        *len1 = freeBytes - (dec->size - dec->put);
    }
}

/* Commits incoming PCM, completing the header before entering ring playback. */
void audioDecEndPut(AudioDec *dec, int size)
{
    if (dec->state == AUDIO_HEADER) {
        unsigned int remaining = sizeof(dec->header) - dec->headerCount;
        int n = remaining < size ? remaining : size;
        dec->headerCount += n;
        if (dec->headerCount >= sizeof(dec->header)) {
            dec->state = AUDIO_PRESET;
            if (g_audioDecVerbosity)
                printf("-------- audio information --------------------\n");
            if (g_audioDecVerbosity)
                printf("[%c%c%c%c]\n"
                       "header size:                            %d\n"
                       "type(0:PCM big, 1:PCM little, 2:ADPCM): %d\n"
                       "sampling rate:                          %dHz\n"
                       "channels:                               %d\n"
                       "interleave size:                        %d\n"
                       "interleave start block address:         %d\n"
                       "interleave end block address:           %d\n",
                       dec->header.headerId[0], dec->header.headerId[1],
                       dec->header.headerId[2], dec->header.headerId[3], dec->header.headerSize,
                       dec->header.type, dec->header.rate, dec->header.channels,
                       dec->header.interleave, dec->header.startBlock, dec->header.endBlock);
            if (g_audioDecVerbosity)
                printf("[%c%c%c%c]\ndata size:                              %d\n",
                       dec->header.dataId[0], dec->header.dataId[1],
                       dec->header.dataId[2], dec->header.dataId[3], dec->header.dataSize);
        }
        size -= n;
        VSync();
    }
    dec->put = (dec->put + size) % dec->size;
    dec->count += size;
    dec->total += size;
}

/* Reports whether enough PCM has been transferred to the IOP ring. */
int audioDecIsPreset(AudioDec *dec)
{
    if (dec->iopTotal >= dec->iopSize) {
        if (g_audioDecVerbosity >= 10)
            printf("preset OK\n");
        return 1;
    }
    if (g_audioDecVerbosity >= 10)
        printf("preset NG\n");
    return 0;
}

/* Sets SPU2 volume, starts auto-DMA, and enters audio playback state. */
void audioDecStart(AudioDec *dec)
{
    SpuCommonAttr attr;
    int core;

    if (g_audioDecVerbosity)
        printf("===>audioDecStart\n");
    for (core = 0; core < 2; core++) {
        sceSpu2Remote(1, rSpuSetCore, core);
        attr.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
        attr.mvol.right = attr.mvol.left = 0x3fff;
        sceSpu2Remote(1, rSpuSetCommonAttr, &attr);
    }
    VSync();
    sceSpu2Remote(1, rSpuAutoDMAWrite, dec->iopBase, dec->iopSize / 512 * 512, 1);
    dec->state = AUDIO_PLAY;
    if (g_audioDecVerbosity >= 10)
        printf("<===audioDecStart 0x%08x + %dbyte\n", dec->iopBase, dec->iopSize / 512 * 512);
}
