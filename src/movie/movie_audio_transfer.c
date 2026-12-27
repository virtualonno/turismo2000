#include <librspu2.h>
#include <eekernel.h>
#include <sif.h>
#include "c_library.h"
#include "spu2_remote.h"
/* Transfers decoded PCM ring data to the SPU2 IOP DMA ring. */
#include "movie_decoder.h"

int g_audioDecVerbosity = 0;

/* Sends complete 512-byte PCM blocks into the available IOP DMA window. */
int audioDecSendToIOP(AudioDec *dec)
{
    int dst0, len0, dst1, len1;
    int status, play, get, available, first, second;
    unsigned char *src0, *src1;
    int sent = 0;

    switch (dec->state) {
    case AUDIO_HEADER:
        return 0;
    case AUDIO_PRESET:
        dst0 = dec->iopBase + dec->iopTotal % dec->iopSize;
        len0 = dec->iopSize - dec->iopTotal;
        dst1 = 0;
        len1 = 0;
        break;
    case AUDIO_PLAY:
        status = sceSpu2Remote(1, rSpuAutoDMAGetStatus);
        play = (status & 0xffffff) - dec->iopBase;
        if (g_audioDecVerbosity >= 100)
            printf("au_state_play: %08x %08x %d\n", status, dec->iopBase, play);
        if (play < 0)
            printf("WARNING: illegal DMA address\n");
        iopGetArea(&dst0, &len0, &dst1, &len1, dec, play);
        if (g_audioDecVerbosity >= 100)
            printf("au_state_play:%d %d %d\n", play, len0, len1);
        break;
    }
    get = (dec->put - dec->count + dec->size) % dec->size;
    available = dec->count / 512 * 512;
    src0 = dec->data + get;
    src1 = dec->data;
    first = available < dec->size - get ? available : dec->size - get;
    second = available - first;
    if (len0 + len1 >= 512 && first + second >= 512)
        sent = sendToIOP2area(dst0, len0, dst1, len1, src0, first, src1, second);
    else if (g_audioDecVerbosity >= 10)
        printf("sendToIOP2area skip\n");
    dec->count -= sent;
    dec->iopTotal += sent;
    dec->iopPut = (dec->iopPut + sent) % dec->iopSize;
    return sent;
}

/* Computes the wrapped IOP destination window while preserving one DMA block. */
void iopGetArea(int *dest0, int *len0, int *dest1, int *len1, AudioDec *dec, int play)
{
    /* Keep one DMA block clear of the playback cursor. */
    int available = (play + dec->iopSize - dec->iopPut - 512) % dec->iopSize;

    available = available / 512 * 512;
    if (available <= dec->iopSize - dec->iopPut) {
        *dest0 = dec->iopBase + dec->iopPut;
        *len0 = available;
        *dest1 = 0;
        *len1 = 0;
    } else {
        *dest0 = dec->iopBase + dec->iopPut;
        *len0 = dec->iopSize - dec->iopPut;
        *dest1 = dec->iopBase;
        *len1 = available - (dec->iopSize - dec->iopPut);
    }
}

/* Sends a wrapped PCM source into a possibly wrapped IOP destination. */
int sendToIOP2area(int dest0, int destinationLen0, int dest1, int destinationLen1, unsigned char *src0,
                   int srcLen0, unsigned char *src1, int srcLen1)
{
    int capacity = destinationLen0 + destinationLen1;
    int total = srcLen0 + srcLen1;

    if (capacity < total) {
        int excess = total - capacity;
        if (excess >= srcLen1) {
            srcLen0 -= excess - srcLen1;
            srcLen1 = 0;
        } else {
            srcLen1 -= excess;
        }
    }
    if (destinationLen0 <= srcLen0) {
        sendToIOP(dest0, src0, destinationLen0);
        sendToIOP(dest1, src0 + destinationLen0, srcLen0 - destinationLen0);
        sendToIOP(dest1 + srcLen0 - destinationLen0, src1, srcLen1);
    } else if (destinationLen0 - srcLen0 <= srcLen1) {
        sendToIOP(dest0, src0, srcLen0);
        sendToIOP(dest0 + srcLen0, src1, destinationLen0 - srcLen0);
        sendToIOP(dest1, src1 + destinationLen0 - srcLen0, srcLen1 - (destinationLen0 - srcLen0));
    } else {
        sendToIOP(dest0, src0, srcLen0);
        sendToIOP(dest0 + srcLen0, src1, srcLen1);
    }
    return srcLen0 + srcLen1;
}

/* Performs one synchronous SIF DMA transfer to IOP memory. */
int sendToIOP(int dest, unsigned char *src, int size)
{
    sceSifDmaData dma;
    unsigned int id;
    int count;

    if (size <= 0)
        return 0;
    if (g_audioDecVerbosity >= 100)
        printf("sendToIOP\n");
    dma.data = (unsigned int)src;
    dma.addr = dest;
    dma.size = size;
    dma.mode = 0;
    FlushCache(0);
    id = sceSifSetDma(&dma, 1);
    count = 0;
    while (sceSifDmaStat(id) >= 0)
        count++;
    if (g_audioDecVerbosity >= 100)
        printf("IOP send:%d wait %d count\n", size, count);
    return size;
}
