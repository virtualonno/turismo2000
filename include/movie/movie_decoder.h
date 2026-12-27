#ifndef MOVIE_DECODER_H
#define MOVIE_DECODER_H

/* Buffers and decoders of a movie: the disc fills a ReadBuf, the demultiplexer
   splits it into a VideoDec and an AudioDec, and decoded pictures wait in a VoBuf. */

#include <libmpeg.h>
#include <libipu.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Ring of the bytes read from disc. */
typedef struct ReadBuf {
    unsigned char data[0x50000];
    int put, count, size;
} ReadBuf;

/* Start of the audio stream: a "SShd" and a "SSbd" chunk header. */
typedef struct AudioHeader {
    char headerId[4];
    int headerSize, type, rate, channels, interleave, startBlock, endBlock;
    char dataId[4];
    int dataSize;
} AudioHeader;

enum { AUDIO_HEADER, AUDIO_PRESET, AUDIO_PLAY };

/* Audio ring on the EE and the ring on the IOP that is played from. */
typedef struct AudioDec {
    int state;
    AudioHeader header;
    int headerCount;
    unsigned char *data;
    int put, count, size, total;
    int iopBase, iopSize, iopPut, iopTotal;
} AudioDec;

struct ViTimeStamp {
    long pts, dts;
    int pos, len;               /* part of the input ring the times belong to */
};

/* How a decoded picture is shown: one field after the other, each by a display list. */
struct VoTag {
    int fields;                 /* fields still to be shown */
    char unused4[60];
    unsigned char lists[5][0x20200];    /* the first two are used */
};

/* Ring of decoded pictures, each with the DMA tags that display it. */
struct VoBuf {
    unsigned int (*data)[720 * 480];
    struct VoTag *tags;
    volatile int writeIndex, count;
    int capacity;
};

enum { VIDEO_DEC_RUN, VIDEO_DEC_ABORT, VIDEO_DEC_FLUSH, VIDEO_DEC_END };

/* Input ring of the IPU. Its blocks are chained by DMA tags. */
struct ViBuf {
    u_long128 *data;
    u_long128 *tags;
    int blocks;
    int dmaStart, dmaBlocks, readBytes, size;
    sceIpuDmaEnv env;
    int sema, active;
    long totalBytes;
    struct ViTimeStamp *timestamps;
    int capacity, count, writeIndex;
};

struct VideoDec {
    sceMpeg mpeg;
    struct ViBuf input;
    int state;
    int unused172[3];           /* semaphore and handler slots left unused by videodec.c */
};

/* movie_demux.c */
int videoCallback(sceMpeg *mp, sceMpegCbDataStr *stream, ReadBuf *buf);
int pcmCallback(sceMpeg *mp, sceMpegCbDataStr *stream, ReadBuf *buf);
int copy2area(unsigned char *dest0, int destinationLen0, unsigned char *dest1, int destinationLen1,
              unsigned char *src0, int srcLen0, unsigned char *src1, int srcLen1);
void readBufCreate(ReadBuf *buf);
void readBufReset(ReadBuf *buf);
void readBufDelete(ReadBuf *buf);
int readBufBeginPut(ReadBuf *buf, unsigned char **dest);
void readBufEndPut(ReadBuf *buf, int size);
int readBufBeginGet(ReadBuf *buf, unsigned char **src);
int readBufEndGet(ReadBuf *buf, int size);
int audioDecCreate(AudioDec *dec, unsigned char *data, int size, int iopSize);
void audioDecReset(AudioDec *dec);
int audioDecDelete(AudioDec *dec);
void audioDecBeginPut(AudioDec *dec, unsigned char **dest0, int *len0,
                      unsigned char **dest1, int *len1);
void audioDecEndPut(AudioDec *dec, int size);
int audioDecIsPreset(AudioDec *dec);
void audioDecStart(AudioDec *dec);

/* movie_audio_transfer.c */
int audioDecSendToIOP(AudioDec *dec);
void iopGetArea(int *dest0, int *len0, int *dest1, int *len1, AudioDec *dec, int play);
int sendToIOP2area(int dest0, int destinationLen0, int dest1, int destinationLen1,
                   unsigned char *src0, int srcLen0, unsigned char *src1, int srcLen1);
int sendToIOP(int dest, unsigned char *src, int size);

/* videodec.c */
int videoDecCreate(struct VideoDec *dec, unsigned char *work, int workSize,
                   u_long128 *data, u_long128 *tags, int blocks,
                   struct ViTimeStamp *timestamps, int capacity);
int videoDecSetStream(struct VideoDec *dec, int type, int channel,
                      int (*callback)(sceMpeg *, sceMpegCbDataStr *, ReadBuf *), ReadBuf *data);
void videoDecBeginPut(struct VideoDec *dec, unsigned char **dest0, int *len0,
                      unsigned char **dest1, int *len1);
void videoDecEndPut(struct VideoDec *dec, int size);
void videoDecReset(struct VideoDec *dec);
int videoDecDelete(struct VideoDec *dec);
void videoDecAbort(struct VideoDec *dec);
int videoDecGetState(struct VideoDec *dec);
int videoDecSetState(struct VideoDec *dec, int state);
int videoDecPutTs(struct VideoDec *dec, long pts, long dts, unsigned char *start, int len);
int videoDecInputSpaceCount(struct VideoDec *dec);
int videoDecFlush(struct VideoDec *dec);
int videoDecIsFlushed(struct VideoDec *dec);
void videoDecMain(struct VideoDec *dec);

int voBufCreate(struct VoBuf *vo, unsigned int (*data)[720 * 480], struct VoTag *tags,
                int capacity);
void voBufDelete(struct VoBuf *vo);
void voBufPrint(struct VoBuf *vo);
void voBufReset(struct VoBuf *vo);
int voBufIsFull(struct VoBuf *vo);
void voBufIncCount(struct VoBuf *vo);
unsigned int *voBufGetData(struct VoBuf *vo);
unsigned int *voBufGetOutputData(struct VoBuf *vo);
int voBufIsEmpty(struct VoBuf *vo);
struct VoTag *voBufGetTag(struct VoBuf *vo);
void voBufDecCount(struct VoBuf *vo);

void beginDisplayTags(unsigned int base, unsigned int size);
int endDisplayTags(unsigned int *size);
void makeDisplayTags(int field, unsigned int *image, int width, int height,
                     int x, int y, int w, int h, int imageWidth, int imageHeight);

/* tmpmpeg.cpp */
void yieldToMainThread(void);
void wakeMainThread(void);

extern struct VideoDec g_mpegVideoDec;
extern struct VoBuf g_mpegVoBuf;
extern AudioDec g_mpegAudioDec;
extern int g_movieForeground;
extern int g_videoDecThread;             /* the thread that decodes the pictures */
extern int g_audioDecVerbosity, g_videoDecVerbosity;

#ifdef __cplusplus
}
#endif

#endif
