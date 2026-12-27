#include <eekernel.h>
#include <sif.h>
#include <libmpeg.h>
#include <libipu.h>
#include "c_library.h"
#include "ee_scalar.h"
#include "ee_fpu.h"
#include "ee_hw_regs.h"
#include "ee_vu0.h"
#include "movie_decoder.h"
#include "particle_field.h"
#include "pgl_context.h"

enum {
    VI_BLOCK_SIZE = 2048,
    VI_TAG_NEXT = 2,
    VI_TAG_REF = 3,
    VI_VIF_NOP = 0,
    VI_TEX_BASE_LEVEL = 0
};

typedef char VideoDecLayoutCheck[sizeof(sceMpeg) == 72 && sizeof(struct ViBuf) == 96 &&
                                 sizeof(struct VideoDec) == 184 ? 1 : -1];

void videoDecSetDecodeMode(struct VideoDec *dec, int ni, int np, int nb);
int videoDecInputCount(struct VideoDec *dec);
void printAllThreadStatus(void);
int decodePictures(struct VideoDec *dec);
int mpegError(sceMpeg *mp, sceMpegCbData *data, void *arg);
int mpegNodata(sceMpeg *mp, sceMpegCbData *data, void *arg);
int mpegStopDMA(sceMpeg *mp, sceMpegCbData *data, void *arg);
int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *data, void *arg);
int mpegBackground(sceMpeg *mp, sceMpegCbData *data, void *arg);
int mpegTimeStamp(sceMpeg *mp, sceMpegCbData *data, void *arg);
int cpy2area(unsigned char *dest0, int destinationLen0, unsigned char *dest1, int destinationLen1,
             unsigned char *src0, int srcLen0, unsigned char *src1, int srcLen1);
void proceedAudio(void);
int printThreadStatus(int status);

int getFIFOindex(struct ViBuf *buf, unsigned int addr);
void setD3_CHCR(unsigned int chcr);
void setD4_CHCR(unsigned int chcr);
void scTag2(ee_u64 *tag, unsigned int addr, unsigned int id, unsigned int qwc);
int viBufCreate(struct ViBuf *buf, u_long128 *data, u_long128 *tags, int blocks,
                struct ViTimeStamp *timestamps, int capacity);
int viBufReset(struct ViBuf *buf);
void viBufBeginPut(struct ViBuf *buf, unsigned char **dest0, int *len0,
                   unsigned char **dest1, int *len1);
void viBufEndPut(struct ViBuf *buf, int bytes);
int viBufAddDMA(struct ViBuf *buf);
int viBufStopDMA(struct ViBuf *buf);
int viBufRestartDMA(struct ViBuf *buf);
int viBufDelete(struct ViBuf *buf);
int viBufIsActive(struct ViBuf *buf);
int viBufCount(struct ViBuf *buf);
void viBufFlush(struct ViBuf *buf);
int viBufModifyPts(struct ViBuf *buf, struct ViTimeStamp *stamp);
int viBufPutTs(struct ViBuf *buf, struct ViTimeStamp *stamp);
int viBufGetTs(struct ViBuf *buf, struct ViTimeStamp *stamp);

int g_videoDecVerbosity = 1;
static unsigned int g_particleRandomState;
static float g_particleFieldCenter[4] __attribute__((aligned(16)));

void appendTexturedSprite(int x0, int y0, int x1, int y1,
                          int textureLeft, int textureTop, int textureRight, int textureBottom);

int videoDecCreate(struct VideoDec *dec, unsigned char *work, int workSize,
                   u_long128 *data, u_long128 *tags, int blocks,
                   struct ViTimeStamp *timestamps, int capacity)
{
    sceMpeg *mp = &dec->mpeg;

    sceMpegCreate(mp, work, workSize);
    sceMpegAddCallback(mp, sceMpegCbError, mpegError, 0);
    sceMpegAddCallback(mp, sceMpegCbNodata, mpegNodata, 0);
    sceMpegAddCallback(mp, sceMpegCbStopDMA, mpegStopDMA, 0);
    sceMpegAddCallback(mp, sceMpegCbRestartDMA, mpegRestartDMA, 0);
    sceMpegAddCallback(mp, sceMpegCbBackground, mpegBackground, 0);
    sceMpegAddCallback(mp, sceMpegCbTimeStamp, mpegTimeStamp, 0);
    videoDecReset(dec);
    viBufCreate(&dec->input, data, tags, blocks, timestamps, capacity);
    return 1;
}

void videoDecSetDecodeMode(struct VideoDec *dec, int ni, int np, int nb)
{
    sceMpegSetDecodeMode(&dec->mpeg, ni, np, nb);
}

int videoDecSetStream(struct VideoDec *dec, int type, int channel,
                      int (*callback)(sceMpeg *, sceMpegCbDataStr *, ReadBuf *), ReadBuf *data)
{
    sceMpegAddStrCallback(&dec->mpeg, type, channel, (sceMpegCallback)callback, data);
    return 1;
}

void videoDecBeginPut(struct VideoDec *dec, unsigned char **dest0, int *len0,
                      unsigned char **dest1, int *len1)
{
    viBufBeginPut(&dec->input, dest0, len0, dest1, len1);
}

void videoDecEndPut(struct VideoDec *dec, int size)
{
    viBufEndPut(&dec->input, size);
}

void videoDecReset(struct VideoDec *dec)
{
    dec->state = VIDEO_DEC_RUN;
}

int videoDecDelete(struct VideoDec *dec)
{
    viBufDelete(&dec->input);
    sceMpegDelete(&dec->mpeg);
    return 1;
}

void videoDecAbort(struct VideoDec *dec)
{
    dec->state = VIDEO_DEC_ABORT;
}

int videoDecGetState(struct VideoDec *dec)
{
    return dec->state;
}

int videoDecSetState(struct VideoDec *dec, int state)
{
    int old = dec->state;
    dec->state = state;
    return old;
}

/* The MPEG callbacks consume timestamps from the process-wide decoder instance. */
int videoDecPutTs(struct VideoDec *dec, long pts, long dts, unsigned char *start, int len)
{
    struct ViTimeStamp stamp;
    stamp.pts = pts;
    stamp.dts = dts;
    stamp.pos = start - (unsigned char *)dec->input.data;
    stamp.len = len;
    return viBufPutTs(&g_mpegVideoDec.input, &stamp);
}

int videoDecInputCount(struct VideoDec *dec)
{
    return viBufCount(&dec->input);
}

int videoDecInputSpaceCount(struct VideoDec *dec)
{
    unsigned char *dest0;
    int len0;
    unsigned char *dest1;
    int len1;
    videoDecBeginPut(dec, &dest0, &len0, &dest1, &len1);
    return len0 + len1;
}

int videoDecFlush(struct VideoDec *dec)
{
    unsigned char sequenceEnd[4] = { 0x00, 0x00, 0x01, 0xb7 };
    unsigned char *dest0;
    int len0;
    unsigned char *dest1;
    int len1, copied;

    videoDecBeginPut(dec, &dest0, &len0, &dest1, &len1);
    if (len0 + len1 < 4)
        return 0;
    copied = cpy2area((unsigned char *)EE_UNCACHED(dest0), len0,
                      (unsigned char *)EE_UNCACHED(dest1), len1, sequenceEnd, 4, 0, 0);
    videoDecEndPut(&g_mpegVideoDec, copied);
    viBufFlush(&dec->input);
    if (!dec->state)
        dec->state = VIDEO_DEC_FLUSH;
    return 1;
}

int videoDecIsFlushed(struct VideoDec *dec)
{
    int done = 0;
    if (!videoDecInputCount(dec))
        done = sceMpegIsRefBuffEmpty(&dec->mpeg) != 0;
    return done;
}

void printAllThreadStatus(void)
{
    struct ThreadParam status;
    int current = GetThreadId();
    int id;

    for (id = 1; printThreadStatus(ReferThreadStatus(id, &status)); id++)
        printf(id == current ? "[%d]*\n" : "[%d]\n", id);
}

void videoDecMain(struct VideoDec *dec)
{
    int thr;

    viBufReset(&dec->input);
    voBufReset(&g_mpegVoBuf);
    decodePictures(dec);
    videoDecDelete(dec);
    videoDecSetState(dec, VIDEO_DEC_END);
    if (g_videoDecVerbosity)
        printf("decoder thread die.\n");
    thr = g_videoDecThread;
    if (thr != GetThreadId())
        pglAssertFailed("thr == GetThreadId()", "videodec.c", 315);
    g_videoDecThread = 0;
    wakeMainThread();
    CancelWakeupThread(thr);
    ExitDeleteThread();
}

int decodePictures(struct VideoDec *dec)
{
    int result = 1;
    sceMpeg *mp = &dec->mpeg;
    unsigned int *picture;

    if (g_videoDecVerbosity >= 10)
        printf("decoder start\n");
    while (!sceMpegIsEnd(&dec->mpeg)) {
        if (g_videoDecVerbosity >= 10)
            printf("decoder 1\n");
        if (videoDecGetState(dec) == VIDEO_DEC_ABORT) {
            result = -1;
            if (g_videoDecVerbosity >= 2)
                printf("decode thread: aborted\n");
            break;
        }
        if (g_videoDecVerbosity >= 10)
            printf("decoder2\n");
        while (!(picture = voBufGetData(&g_mpegVoBuf))) {
            switch (g_movieForeground) {
            case 0:
                SleepThread();
                break;
            case 1:
                SleepThread();
                break;
            }
        }
        if (g_videoDecVerbosity >= 10)
            printf("decoder3\n");
        if (sceMpegGetPicture(mp, (sceIpuRGB32 *)picture, 720 * 480 / (16 * 16)) < 0) {
            if (g_videoDecVerbosity >= 2)
                printf("sceMpegGetPicture() decode error");
        }
        if (g_videoDecVerbosity >= 10)
            printf("decoder4\n");
        voBufIncCount(&g_mpegVoBuf);
        if (g_videoDecVerbosity >= 10)
            printf("decoder5\n");
    }
    if (g_videoDecVerbosity >= 2)
        printf("decoder end\n");
    sceMpegReset(mp);
    return result;
}

int mpegError(sceMpeg *mp, sceMpegCbData *data, void *arg)
{
    if (g_videoDecVerbosity)
        printf("mpegError: %s. abort.\n", data->error.errMessage);
    videoDecAbort(&g_mpegVideoDec);
    sceMpegReset(mp);
    return 1;
}

int mpegNodata(sceMpeg *mp, sceMpegCbData *data, void *arg)
{
    if (g_movieForeground == 1)
        yieldToMainThread();
    viBufAddDMA(&g_mpegVideoDec.input);
    if (g_videoDecVerbosity > 90)
        printf(".\n");
    return 1;
}

int mpegStopDMA(sceMpeg *mp, sceMpegCbData *data, void *arg)
{
    viBufStopDMA(&g_mpegVideoDec.input);
    return 1;
}

int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *data, void *arg)
{
    viBufRestartDMA(&g_mpegVideoDec.input);
    return 1;
}

int mpegBackground(sceMpeg *mp, sceMpegCbData *data, void *arg)
{
    proceedAudio();
    return 1;
}

int mpegTimeStamp(sceMpeg *mp, sceMpegCbData *data, void *arg)
{
    struct ViTimeStamp stamp;
    viBufGetTs(&g_mpegVideoDec.input, &stamp);
    data->ts.pts = stamp.pts;
    data->ts.dts = stamp.dts;
    return 1;
}

int cpy2area(unsigned char *dest0, int destinationLen0, unsigned char *dest1, int destinationLen1,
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

void proceedAudio(void)
{
    audioDecSendToIOP(&g_mpegAudioDec);
}

static __inline__ int viContainsPosition(int pos, int start, int len, int size)
{
    return (pos + size - start) % size < len;
}

/* VU0 truncates toward zero. Negative offsets use the next interval,
   including the upper endpoint for negative multiples of the span. */
static __inline__ float particleRemainder(float offset, float span)
{
    return vu0PositiveRemainder(offset, span);
}

int printThreadStatus(int status)
{
    if (g_videoDecVerbosity)
        printf("status: ");
    switch (status) {
    default:
        printf("invalid thread status. fatal.\n");
        return 0;
    case THS_RUN:
        if (g_videoDecVerbosity)
            printf("RUN");
        break;
    case THS_READY:
        if (g_videoDecVerbosity)
            printf("READY");
        break;
    case THS_WAIT:
        if (g_videoDecVerbosity)
            printf("WAIT");
        break;
    case THS_SUSPEND:
        if (g_videoDecVerbosity)
            printf("SUSPEND");
        break;
    case THS_WAITSUSPEND:
        if (g_videoDecVerbosity)
            printf("WAITSUSPEND");
        break;
    case THS_DORMANT:
        if (g_videoDecVerbosity)
            printf("DORMANT");
        break;
    }
    return 1;
}

/* Callers expect an int, but nothing is returned. */
int voBufCreate(struct VoBuf *vo, unsigned int (*data)[720 * 480], struct VoTag *tags,
                int capacity)
{
    volatile struct VoBuf *ring = vo;
    int i;

    ring->count = 0;
    ring->data = data;
    ring->writeIndex = 0;
    vo->capacity = capacity;
    ring->tags = tags;
    for (i = 0; i < capacity; ++i)
        tags[i].fields = 0;
}

void voBufDelete(struct VoBuf *vo)
{
}

void voBufPrint(struct VoBuf *vo)
{
    printf("count=%d write=%d size=%d\n", vo->count, vo->writeIndex, vo->capacity);
}

void voBufReset(struct VoBuf *vo)
{
    vo->count = 0;
    vo->writeIndex = 0;
}

int voBufIsFull(struct VoBuf *vo)
{
    return vo->count == vo->capacity;
}

void voBufIncCount(struct VoBuf *vo)
{
    DI();
    vo->tags[vo->writeIndex].fields = 2;
    vo->count++;
    vo->writeIndex = (vo->writeIndex + 1) % vo->capacity;
    EI();
}

unsigned int *voBufGetData(struct VoBuf *vo)
{
    return !voBufIsFull(vo) ? vo->data[vo->writeIndex] : 0;
}

unsigned int *voBufGetOutputData(struct VoBuf *vo)
{
    if (voBufIsEmpty(vo))
        return 0;
    return vo->data[(vo->writeIndex - vo->count + vo->capacity) % vo->capacity];
}

int voBufIsEmpty(struct VoBuf *vo)
{
    return vo->count == 0;
}

struct VoTag *voBufGetTag(struct VoBuf *vo)
{
    if (!voBufIsEmpty(vo))
        return &vo->tags[(vo->writeIndex - vo->count + vo->capacity) % vo->capacity];
    return 0;
}

void voBufDecCount(struct VoBuf *vo)
{
    if (vo->count > 0)
        vo->count--;
    if (g_movieForeground == 1)
        iWakeupThread(g_videoDecThread);
}

void beginDisplayTags(unsigned int base, unsigned int size)
{
    gPglContext.packet = gPglContext.chainStart = (struct PglPacket *)EE_UNCACHED(base);
    gPglContext.packetEnd = (struct PglPacket *)EE_UNCACHED(base + size);
}

int endDisplayTags(unsigned int *size)
{
    struct PglContext *ctx = &gPglContext;
    struct PglDmaTag *tag = (struct PglDmaTag *)ctx->packet;
    unsigned char *start = (unsigned char *)ctx->chainStart;
    unsigned int used;

    tag->command = PGL_DMA_END | 1;
    tag->address = 0;
    tag->vif0 = VI_VIF_NOP;
    tag->vif1 = VI_VIF_NOP;
    ctx->packet = (struct PglPacket *)(tag + 2);
    used = (unsigned char *)ctx->packet - start;
    if (size)
        *size = used;
    return used > (unsigned char *)ctx->packetEnd - (unsigned char *)ctx->chainStart;
}

void makeDisplayTags(int field, unsigned int *image, int width, int height,
                     int x, int y, int w, int h, int imageWidth, int imageHeight)
{
    union PglTransferBuffer target;
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *shrink, *show;
    int pitch;
    /* The second field starts at a 32-line boundary. Its texture origin
       advances one texel (16 UV units) from the half-texel centre. */
    int rows = (height + 31) & ~31;
    int y0 = (rows + height) << 5;
    int y1 = y0 + ((imageHeight / 2) << 4);
    int x1 = imageWidth << 4;
    int textureLeft, textureTop, textureRight, textureBottom;
    int left, top, right, bottom, srcLeft, srcTop, srcRight, srcBottom;

    if (!field) {
        textureLeft = 8;
        textureTop = 8;
        textureRight = x1 + 8;
        textureBottom = (imageHeight << 4) + 8;
        left = x << 4;
        top = y << 4;
        right = left + (w << 4);
        bottom = top + (h << 4);
    } else {
        textureLeft = 8;
        textureTop = 24;
        textureRight = x1 + 8;
        textureBottom = (imageHeight << 4) + 24;
        left = x << 4;
        top = (y + rows) << 4;
        right = left + (w << 4);
        bottom = top + (h << 4);
    }
    srcLeft = 8;
    srcTop = (height << 5) + 8;
    srcRight = (imageWidth << 4) + 8;
    srcBottom = srcTop + ((imageHeight / 2) << 4);
    pitch = (width + 63) & ~63;
    target.frame.base = (unsigned int)(pitch * ((height + 31) & ~31)) >> 5;
    target.frame.stride = pitch >> 6;
    target.frame.format = PGL_PSMCT32;

    if (!field) {
        int i, j;
        unsigned int addr;
        int cols, lines;
        int qwc;
        struct PglPacket *setup = ctx->packet;

        setup->data = PGL_DMA_CNT | 3;
        setup->reg = 0;
        ctx->packet = setup + 4;
        PGL_SET(setup + 1, GIF_PACKED_AD, PGL_OPEN_WRITES_TAG(2));
        PGL_SET_WORDS(setup + 2, GS_REG_BITBLTBUF, 0, target.word);
        PGL_SET_WORDS(setup + 3, GS_REG_TRXREG, 16, 16);

        /* One 16 by 16 RGBA macroblock occupies 64 DMA quadwords. */
        cols = imageWidth >> 4;
        lines = imageHeight >> 4;
        addr = EE_PHYSICAL(image);
        qwc = 16 * 16 * 4 / 16;
        for (i = 0; i < cols; i++) {
            for (j = 0; j < lines; j++) {
                struct PglPacket *packet = ctx->packet;
                struct PglDmaTag *tag;

                packet->data = PGL_DMA_CNT | 4;
                packet->reg = 0;
                ctx->packet = packet + 5;
                PGL_SET(packet + 1, GIF_PACKED_AD, PGL_OPEN_WRITES_TAG(2));
                PGL_SET_WORDS(packet + 2, GS_REG_TRXPOS, 0, (j << 20) | (i << 4));
                PGL_SET(packet + 3, GS_REG_TRXDIR, 0);
                PGL_SET(packet + 4, 0, PGL_OPEN_IMAGE_TAG(qwc));
                tag = (struct PglDmaTag *)ctx->packet;
                tag->command = PGL_DMA_REF | qwc;
                tag->address = addr;
                tag->vif0 = VI_VIF_NOP;
                tag->vif1 = VI_VIF_NOP;
                ctx->packet = (struct PglPacket *)(tag + 1);
                addr += 1024;
            }
        }
    }

    /* The first sprite halves the height of the picture in a work area behind the frame
       buffers, the second draws the result on the screen, smoothed. */
    shrink = ctx->packet;
    shrink->data = PGL_DMA_CNT | 4;
    shrink->reg = 0;
    ctx->packet = shrink + 5;
    PGL_SET(shrink + 1, GIF_PACKED_AD, PGL_OPEN_WRITES_TAG(3));
    PGL_SET(shrink + 2, GS_REG_TEXFLUSH, 0);
    PGL_SET(shrink + 3, GS_REG_TEX1, 0);
    PGL_SET(shrink + 4, GS_REG_TEX0,
            target.frame.base | ((unsigned long)target.frame.stride << 14) |
            ((unsigned long)target.frame.format << 20) | (10UL << 26) | (10UL << 30) |
            (1UL << 35));
    appendTexturedSprite(0, y0, x1, y1, textureLeft, textureTop, textureRight, textureBottom);

    show = ctx->packet;
    show->data = PGL_DMA_CNT | 3;
    show->reg = 0;
    ctx->packet = show + 4;
    PGL_SET(show + 1, GIF_PACKED_AD, PGL_OPEN_WRITES_TAG(2));
    PGL_SET(show + 2, GS_REG_TEXFLUSH, 0);
    PGL_SET(show + 3, GS_REG_TEX1, 96);
    appendTexturedSprite(left, top, right, bottom, srcLeft, srcTop, srcRight, srcBottom);
}

void appendTexturedSprite(int x0, int y0, int x1, int y1,
                          int textureLeft, int textureTop, int textureRight, int textureBottom)
{
    struct PglContext *ctx = &gPglContext;
    struct PglPacket *packet = ctx->packet;
    unsigned long prim = (unsigned short)(ctx->prim | PGL_PRIM_SPRITE | PGL_PRIM_TEXTURE |
                                          PGL_PRIM_TEXELS);

    ctx->packet += 7;
    packet->data = PGL_DMA_CNT | 6;
    packet->reg = 0;
    PGL_SET(packet + 1, GIF_PACKED_AD, PGL_WRITES_TAG(5));
    PGL_SET(packet + 2, GS_REG_PRIM, prim);
    PGL_SET(packet + 3, GS_REG_UV, textureLeft | (textureTop << 16));
    PGL_SET(packet + 4, GS_REG_XYZ2, x0 | (y0 << 16));
    PGL_SET(packet + 5, GS_REG_UV, textureRight | (textureBottom << 16));
    PGL_SET(packet + 6, GS_REG_XYZ2, x1 | (y1 << 16));
}

int getFIFOindex(struct ViBuf *buf, unsigned int addr)
{
    /* The tag after the last block links back to the start of the ring. */
    unsigned int link = buf->blocks * sizeof(*buf->tags) + (unsigned int)buf->tags;
    if (addr == EE_PHYSICAL(link + sizeof(*buf->tags)))
        return 0;
    return (addr - (unsigned int)buf->data) / VI_BLOCK_SIZE;
}

void setD3_CHCR(unsigned int chcr)
{
    DI();
    DPUT_D_ENABLEW(DGET_D_ENABLER() | D_ENABLEW_CPND_M);
    DPUT_D3_CHCR(chcr);
    DPUT_D_ENABLEW(DGET_D_ENABLER() & ~D_ENABLEW_CPND_M);
    EI();
}

void setD4_CHCR(unsigned int chcr)
{
    DI();
    DPUT_D_ENABLEW(DGET_D_ENABLER() | D_ENABLEW_CPND_M);
    DPUT_D4_CHCR(chcr);
    DPUT_D_ENABLEW(DGET_D_ENABLER() & ~D_ENABLEW_CPND_M);
    EI();
}

void scTag2(ee_u64 *tag, unsigned int addr, unsigned int id, unsigned int qwc)
{
    *tag = ((ee_u64)addr << 32) | ((ee_u64)id << 28) | qwc;
}

int viBufCreate(struct ViBuf *buf, u_long128 *data, u_long128 *tags, int blocks,
                struct ViTimeStamp *timestamps, int capacity)
{
    struct SemaParam sema;

    buf->data = data;
    buf->tags = (u_long128 *)EE_UNCACHED(tags);
    buf->blocks = blocks;
    buf->size = blocks * VI_BLOCK_SIZE;
    buf->timestamps = timestamps;
    buf->capacity = capacity;
    sema.initCount = 1;
    sema.maxCount = 1;
    buf->sema = CreateSema(&sema);
    viBufReset(buf);
    buf->totalBytes = 0;
    return 1;
}

int viBufReset(struct ViBuf *buf)
{
    int i;

    buf->active = 1;
    buf->dmaStart = 0;
    buf->dmaBlocks = 0;
    buf->readBytes = 0;
    buf->count = 0;
    buf->writeIndex = 0;
    for (i = 0; i < buf->capacity; i++) {
        struct ViTimeStamp *ts = &buf->timestamps[i];
        ts->pos = 0;
        ts->len = 0;
        ts->pts = -1;
        ts->dts = -1;
    }

    for (i = 0; i < buf->blocks; i++) {
        scTag2((ee_u64 *)&buf->tags[i], EE_PHYSICAL(i * VI_BLOCK_SIZE + (unsigned int)buf->data),
               VI_TAG_REF, VI_BLOCK_SIZE / 16);
    }
    scTag2((ee_u64 *)&buf->tags[i], EE_PHYSICAL(buf->tags), VI_TAG_NEXT, 0);

    DPUT_D4_QWC(0);
    DPUT_D4_MADR(EE_PHYSICAL(buf->data));
    DPUT_D4_TADR(EE_PHYSICAL(buf->tags));
    setD4_CHCR(EE_DMA_FROM_MEMORY | EE_DMA_CHAIN);
    return 1;
}

void viBufBeginPut(struct ViBuf *buf, unsigned char **dest0, int *len0,
                   unsigned char **dest1, int *len1)
{
    int inFlightBlocks, pos, freeBytes;

    WaitSema(buf->sema);
    /* Keep the two blocks ahead of the DMA chain unavailable to the producer. */
    inFlightBlocks = buf->dmaBlocks + 2;
    freeBytes = (buf->blocks - inFlightBlocks) * VI_BLOCK_SIZE - buf->readBytes;
    pos = ((buf->dmaStart + buf->dmaBlocks) * VI_BLOCK_SIZE + buf->readBytes) % buf->size;
    if (freeBytes <= buf->size - pos) {
        *len0 = freeBytes;
        *dest0 = (unsigned char *)buf->data + pos;
        *len1 = 0;
        *dest1 = 0;
    } else {
        *len0 = buf->size - pos;
        *dest0 = (unsigned char *)buf->data + pos;
        *len1 = freeBytes - (buf->size - pos);
        *dest1 = (unsigned char *)buf->data;
    }
    SignalSema(buf->sema);
}

void viBufEndPut(struct ViBuf *buf, int bytes)
{
    WaitSema(buf->sema);
    buf->readBytes += bytes;
    buf->totalBytes += bytes;
    SignalSema(buf->sema);
}

int viBufAddDMA(struct ViBuf *buf)
{
    int extended = 0;
    unsigned int chcr;
    int first, end, block, consumed, index, added, i;

    WaitSema(buf->sema);
    if (!buf->active) {
        printf("DMA ADD not active\n");
        return 0;
    }
    setD4_CHCR(EE_DMA_FROM_MEMORY | EE_DMA_CHAIN);
    chcr = DGET_D4_CHCR();
    block = getFIFOindex(buf, DGET_D4_MADR());
    consumed = (block + buf->blocks - buf->dmaStart) % buf->blocks;
    buf->dmaStart = (buf->dmaStart + consumed) % buf->blocks;
    buf->dmaBlocks -= consumed;
    end = buf->dmaStart + buf->dmaBlocks;
    first = end % buf->blocks;
    added = buf->readBytes / VI_BLOCK_SIZE;
    buf->readBytes -= added * VI_BLOCK_SIZE;

    if (added > 0) {
        int last = (end - 1 + buf->blocks) % buf->blocks;
        scTag2((ee_u64 *)&buf->tags[last], (unsigned int)buf->data + last * VI_BLOCK_SIZE,
               VI_TAG_REF, VI_BLOCK_SIZE / 16);
        extended = 1;
    }
    for (i = 0, index = first; i < added; i++) {
        int id = i == added - 1 ? 0 : VI_TAG_REF;
        scTag2((ee_u64 *)&buf->tags[index], (unsigned int)buf->data + index * VI_BLOCK_SIZE, id,
               VI_BLOCK_SIZE / 16);
        index = (index + 1) % buf->blocks;
    }
    buf->dmaBlocks += added;
    if (buf->dmaBlocks) {
        if (extended)
            chcr = (chcr & 0x0fffffff) | (VI_TAG_REF << 28);
        setD4_CHCR(chcr | D_CHCR_STR_M);
    }
    SignalSema(buf->sema);
    if (!buf->dmaBlocks && !g_movieForeground)
        SleepThread();
    return 1;
}

int viBufStopDMA(struct ViBuf *buf)
{
    WaitSema(buf->sema);
    buf->active = 0;
    setD4_CHCR(EE_DMA_FROM_MEMORY | EE_DMA_CHAIN);
    buf->env.d4madr = DGET_D4_MADR();
    buf->env.d4tadr = DGET_D4_TADR();
    buf->env.d4qwc = DGET_D4_QWC();
    buf->env.d4chcr = DGET_D4_CHCR();

    while (DGET_IPU_CTRL() & IPU_CTRL_OFC_M)
        ;
    setD3_CHCR(0);
    buf->env.d3madr = DGET_D3_MADR();
    buf->env.d3qwc = DGET_D3_QWC();
    buf->env.d3chcr = DGET_D3_CHCR();
    buf->env.ipubp = DGET_IPU_BP();
    buf->env.ipuctrl = DGET_IPU_CTRL();
    SignalSema(buf->sema);
    return 1;
}

int viBufRestartDMA(struct ViBuf *buf)
{
    unsigned int bp = buf->env.ipubp & IPU_BP_BP_M;
    int buffered = ((buf->env.ipubp >> 16) & 3) + ((buf->env.ipubp >> 8) & 15);
    unsigned int madr = buf->env.d4madr - buffered * 16;
    unsigned int tadr = buf->env.d4tadr;
    unsigned int qwc = buf->env.d4qwc + buffered;
    unsigned int chcr = buf->env.d4chcr | D_CHCR_STR_M;
    unsigned int base;
    int tag;

    WaitSema(buf->sema);
    base = (unsigned int)buf->data;
    /* Replay the quadwords that were still in the IPU when DMA stopped. */
    if (madr < base) {
        /* The IPU has wrapped below the ring base; resume from its final segment. */
        qwc = (base - madr) / 16;
        madr += buf->blocks * VI_BLOCK_SIZE;
        tadr = EE_PHYSICAL(buf->tags);
        tag = (buf->env.d4madr == base ||
               buf->env.d4madr == base + buf->blocks * VI_BLOCK_SIZE) ? 0 : VI_TAG_REF;
        chcr = (buf->env.d4chcr & 0x0fffffff) | (tag << 28) | D_CHCR_STR_M;
        if ((buf->blocks - buf->dmaStart) % buf->blocks < 0 ||
            (buf->blocks - buf->dmaStart) % buf->blocks >= buf->dmaBlocks) {
            buf->dmaStart = buf->blocks - 1;
            buf->dmaBlocks++;
        }
    } else {
        /* Otherwise, restart within the current ring segment if its block changed. */
        int oldBlock = getFIFOindex(buf, buf->env.d4madr);
        int block = getFIFOindex(buf, madr);
        if (oldBlock != block) {
            unsigned int start = (unsigned int)buf->data;
            unsigned int pos = start + (buf->env.d4madr - start) % (buf->blocks * VI_BLOCK_SIZE);
            unsigned int end =
                start + ((buf->dmaStart + buf->dmaBlocks) % buf->blocks) * VI_BLOCK_SIZE;
            qwc = (start + oldBlock * VI_BLOCK_SIZE - madr) / 16;
            tadr = EE_PHYSICAL(oldBlock * sizeof(*buf->tags) + (unsigned int)buf->tags);
            tag = pos == end ? 0 : VI_TAG_REF;
            chcr = (buf->env.d4chcr & 0x0fffffff) | (tag << 28) | D_CHCR_STR_M;
            if ((block + buf->blocks - buf->dmaStart) % buf->blocks < 0 ||
                (block + buf->blocks - buf->dmaStart) % buf->blocks >= buf->dmaBlocks) {
                buf->dmaStart = block;
                buf->dmaBlocks++;
            }
        }
    }

    if (buf->env.d3madr && buf->env.d3qwc) {
        DPUT_D3_MADR(buf->env.d3madr);
        DPUT_D3_QWC(buf->env.d3qwc);
        setD3_CHCR(buf->env.d3chcr | D_CHCR_STR_M);
    }
    if (buf->dmaBlocks) {
        while (sceIpuIsBusy())
            ;
        sceIpuBCLR(bp);
        while (sceIpuIsBusy())
            ;
    }
    DPUT_D4_MADR(madr);
    DPUT_D4_TADR(tadr);
    DPUT_D4_QWC(qwc);
    if (buf->dmaBlocks)
        setD4_CHCR(chcr);
    DPUT_IPU_CTRL(buf->env.ipuctrl);
    buf->active = 1;
    SignalSema(buf->sema);
    return 1;
}

int viBufDelete(struct ViBuf *buf)
{
    setD4_CHCR(EE_DMA_FROM_MEMORY | EE_DMA_CHAIN);
    DPUT_D4_QWC(0);
    DPUT_D4_MADR(0);
    DPUT_D4_TADR(0);
    DeleteSema(buf->sema);
    return 1;
}

int viBufIsActive(struct ViBuf *buf)
{
    int active;

    WaitSema(buf->sema);
    active = buf->active;
    SignalSema(buf->sema);
    return active;
}

int viBufCount(struct ViBuf *buf)
{
    int bytes;

    WaitSema(buf->sema);
    bytes = buf->dmaBlocks * VI_BLOCK_SIZE + buf->readBytes;
    SignalSema(buf->sema);
    return bytes;
}

void viBufFlush(struct ViBuf *buf)
{
    WaitSema(buf->sema);
    buf->readBytes = (buf->readBytes + VI_BLOCK_SIZE - 1) / VI_BLOCK_SIZE * VI_BLOCK_SIZE;
    SignalSema(buf->sema);
}

int viBufModifyPts(struct ViBuf *buf, struct ViTimeStamp *stamp)
{
    int more = 1;
    int index = (buf->writeIndex - buf->count + buf->capacity) % buf->capacity;
    int size = buf->blocks * VI_BLOCK_SIZE;

    if (buf->count > 0) {
        while (more) {
            struct ViTimeStamp *old = &buf->timestamps[index];
            if (!old->len || !stamp->len)
                break;
            if ((old->pos + size - stamp->pos) % size < stamp->len) {
                int overlap = stamp->pos + stamp->len - old->pos;
                if (overlap > old->len)
                    overlap = old->len;
                old->pos = (old->pos + overlap) % size;
                old->len -= overlap;
                if (!old->len) {
                    if (old->pts >= 0) {
                        printf("pts is not used");
                        old->pts = -1;
                        old->dts = -1;
                        old->pos = 0;
                        old->len = 0;
                    }
                    buf->count = buf->count - 1 < 0 ? 0 : buf->count - 1;
                }
            } else {
                more = 0;
            }
            index = (index + 1) % buf->capacity;
        }
    }
    return 0;
}

int viBufPutTs(struct ViBuf *buf, struct ViTimeStamp *stamp)
{
    int ok = 0;

    WaitSema(buf->sema);
    if (buf->count < buf->capacity) {
        viBufModifyPts(buf, stamp);
        if (stamp->pts >= 0 || stamp->dts >= 0) {
            buf->timestamps[buf->writeIndex].pts = stamp->pts;
            buf->timestamps[buf->writeIndex].dts = stamp->dts;
            buf->timestamps[buf->writeIndex].pos = stamp->pos;
            buf->timestamps[buf->writeIndex].len = stamp->len;
            buf->count++;
            buf->writeIndex = (buf->writeIndex + 1) % buf->capacity;
        }
        ok = 1;
    }
    SignalSema(buf->sema);
    return ok;
}

int viBufGetTs(struct ViBuf *buf, struct ViTimeStamp *stamp)
{
    int found = 0;
    unsigned int madr = DGET_D4_MADR();
    unsigned int bp = DGET_IPU_BP();
    int buffered = ((bp >> 16) & 3) + ((bp >> 8) & 15);
    int bit = buf->env.ipubp & IPU_BP_BP_M;
    int size = buf->blocks * VI_BLOCK_SIZE;
    int pos, count, writeIndex, i;

    /* Rewind MADR over quadwords already buffered inside the IPU. */
    madr -= buffered * 16;
    WaitSema(buf->sema);
    stamp->pts = -1;
    stamp->dts = -1;
    pos = (madr + (bit >> 3) + size - (unsigned int)buf->data) % size;
    count = buf->count;
    writeIndex = buf->writeIndex;
    for (i = 0; i < count && !found; i++) {
        int index = (writeIndex - count + buf->capacity + i) % buf->capacity;
        struct ViTimeStamp *ts = &buf->timestamps[index];
        if (viContainsPosition(pos, ts->pos, ts->len, size)) {
            found = 1;
            stamp->pts = ts->pts;
            stamp->dts = ts->dts;
            ts->pts = -1;
            ts->dts = -1;
            buf->count -= buf->count > 1 ? 1 : buf->count;
        }
    }
    SignalSema(buf->sema);
    return 1;
}

void seedParticleRandom(unsigned int seed)
{
    g_particleRandomState = seed;
}

float nextParticleRandom(void)
{
    unsigned int bits;

    g_particleRandomState = g_particleRandomState * 0x5d588b65u + 1;
    bits = (g_particleRandomState & 0x007fffff) | 0x3f800000;
    return eeIntBitsToFloat((int)bits);
}

float randomParticleRange(float min, float max)
{
    return (nextParticleRandom() - 1.0f) * (max - min) + min;
}

int randomParticleChance(float probability)
{
    return nextParticleRandom() < probability + 1.0f;
}

void spawnParticle(struct Particle *particle, float radius, float height,
                   float driftX, float riseSpeed, float driftZ)
{
    particle->position[0] = randomParticleRange(-radius, radius);
    particle->position[1] = randomParticleRange(-height * 0.5f, height * 0.5f);
    particle->position[2] = randomParticleRange(-radius, radius);
    particle->position[3] = 1.0f;
    particle->velocity[0] = randomParticleRange(-driftX, driftX);
    particle->velocity[1] = riseSpeed;
    particle->velocity[2] = randomParticleRange(-driftZ, driftZ);
    particle->velocity[3] = 0.0f;
}

int drawParticle(float x, float y, float z, float size)
{
    unsigned int *packet;
    float dx, dy;
    unsigned int xOffset, offset;
    u_long128 xBits;
    unsigned int yBits;
    unsigned int point;
    unsigned int scratch;

    /* Interleave XZ with YW to form (x, y, z, 1) in vf1. */
    EE_VU0_CLIP_POINT_VF1(x, y, z, xBits, yBits, point, scratch);
    if (scratch)
        return 0;

    EE_VU0_PROJECT_PARTICLE_VF1(PGL_VU0_SCALE, PGL_VU0_OFFSET);
    packet = (unsigned int *)pglAppendGIFPacket(16);
    packet[0] = 2;
    packet[1] = PGL_TAG_REGISTERS(1);
    packet[2] = (GIF_PACKED_AD << 4) | GIF_PACKED_AD;
    packet[3] = 0;
    packet[12] = 6 | 0x8000;
    packet[13] = PGL_TAG_DRAWING(2, PGL_PRIM_TRIANGLE_STRIP | PGL_PRIM_TEXTURE | PGL_PRIM_BLEND |
                                    PGL_PRIM_TEXELS);
    packet[14] = 0x43;          /* UV, XYZF2 */
    packet[15] = 0;
    packet[4] = 1;
    packet[5] = 0;
    packet[6] = GS_REG_TEXFLUSH;
    packet[7] = 0;
    packet[8] = 0x80808080;
    packet[9] = 0;
    packet[10] = GS_REG_RGBAQ;
    packet[11] = 0;

    EE_VU0_PARTICLE_SCREEN_BOUNDS();
    dx = size * 0.58f;
    dy = size * 0.5f;
    EE_VU0_LOAD_VF5_XY(dx, dy, xOffset, offset);
    EE_VU0_STORE_VF1_PLUS_VF5_FIXED4(packet + 20);
    EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_XY_VF2(packet + 60);

    EE_VU0_LOAD_VF5_Y_REUSE_X(-dy, xOffset, offset);
    EE_VU0_STORE_VF1_PLUS_VF5_CLAMP_Y_VF2X(packet + 52);
    EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_X_VF2(packet + 28);

    EE_VU0_LOAD_VF5_X_ZERO_Y(dx + dx, offset);
    EE_VU0_STORE_VF1_PLUS_VF5_FIXED4(packet + 36);
    EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_X_VF2(packet + 44);

    EE_VU0_PARTICLE_SHIFT_TO_UV();
    dy = size * 0.45f;
    EE_VU0_LOAD_VF5_XY(dx, dy, xOffset, offset);
    EE_VU0_STORE_VF1_PLUS_VF5_FIXED4(packet + 16);
    EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_XY_ZERO(packet + 56);

    EE_VU0_LOAD_VF5_Y_REUSE_X(-dy, xOffset, offset);
    EE_VU0_STORE_VF1_PLUS_VF5_CLAMP_Y_ZERO(packet + 48);
    EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_X_ZERO(packet + 24);

    EE_VU0_LOAD_VF5_X_ONLY(dx * 1.6f, offset);
    EE_VU0_STORE_VF1_PLUS_VF5_FIXED4(packet + 32);
    EE_VU0_STORE_VF1_MINUS_VF5_CLAMP_X_ZERO(packet + 40);

    return 1;
}

void initializeParticleField(struct ParticleField *field)
{
    int i;

    field->origin[0] = 0.0f;
    field->origin[1] = 0.0f;
    field->origin[2] = 0.0f;
    field->origin[3] = 0.0f;
    field->size = 8.0f;
    field->radius = 32.0f;
    field->height = 8.0f;
    field->distance = 16.0f;
    field->driftX = 0.5f;
    field->riseSpeed = 0.01f;
    field->driftZ = 0.5f;
    for (i = PARTICLE_COUNT - 1; i >= 0; --i)
        spawnParticle(&field->particles[i], field->radius, field->height,
                      field->driftX, field->riseSpeed, field->driftZ);
}

void configureParticleField(struct ParticleField *field, float size, float radius, float height,
                            float distance, float drift, float riseSpeed)
{
    int i;

    field->origin[0] = 0.0f;
    field->origin[1] = 0.0f;
    field->origin[2] = 0.0f;
    field->origin[3] = 0.0f;
    field->size = size;
    field->radius = radius;
    field->height = height;
    field->distance = distance;
    field->driftX = drift;
    field->riseSpeed = riseSpeed;
    field->driftZ = drift;
    for (i = PARTICLE_COUNT - 1; i >= 0; --i)
        spawnParticle(&field->particles[i], field->radius, field->height,
                      field->driftX, field->riseSpeed, field->driftZ);
}

void updateParticleField(struct ParticleField *field)
{
    int i;

    for (i = PARTICLE_COUNT - 1; i >= 0; --i) {
        struct Particle *particle = &field->particles[i];
        particle->position[0] += particle->velocity[0];
        particle->position[1] += particle->velocity[1];
        particle->position[2] += particle->velocity[2];
    }
}

void drawParticleField(struct ParticleField *field, int frame)
{
    struct PglContext *ctx;
    float size, width, scale;
    u_long128 row;
    unsigned int *packet;
    int i;

    g_particleFieldCenter[0] = 0.0f;
    g_particleFieldCenter[1] = 0.0f;
    g_particleFieldCenter[2] = -field->distance;
    g_particleFieldCenter[3] = 1.0f;
    pglPushMatrix();
    pgluInvertRigidMatrix();
    pgluTransformVector(field->origin, g_particleFieldCenter);
    pglPopMatrix();
    ctx = &gPglContext;
    pglDepthMask(0);
    pgluResetTextureState();
    pglTexImage(VI_TEX_BASE_LEVEL, frame, PGL_PSMCT32, ctx->frame.width);
    pglTexSize(ctx->frame.width, ctx->frame.height);
    pglTexParameter(PGL_TEXTURE_MAX_LEVEL, 0);
    pglTexParameter(PGL_TEXTURE_WRAP_S, PGL_REGION_CLAMP);
    pglTexParameter(PGL_TEXTURE_WRAP_T, PGL_REGION_CLAMP);
    pglTexRegion(0, 0, ctx->frame.width);
    pglTexRegion(1, 0, ctx->frame.height);
    pgluFlushRegisters();

    size = field->size;
    /* Load the projection matrix and extract its horizontal scale. */
    EE_VU0_LOAD_PROJECTION_SCALE_X(PGL_VU0_PROJECTION, row, scale);
    width = (1.0f / scale) * (field->radius * 2.0f);
    size *= squareRoot(scale);
    pglBlendFunc(PGL_BLEND_FIXED, 0.5f);
    pgluFlushRegisters();

    packet = (unsigned int *)pglAppendGIFPacket(2);
    packet[0] = 1 | 0x8000;
    packet[1] = PGL_TAG_REGISTERS(1);
    packet[2] = GIF_PACKED_AD;
    packet[3] = 0;
    packet += 4;
    packet[0] = 0x80808080;
    packet[1] = 1;
    packet[2] = GS_REG_RGBAQ;
    packet[3] = 0;
    pgluLoadVuTransform();
    vu0Nop();
    for (i = PARTICLE_COUNT - 1; i >= 0; --i)
        drawWrappedParticle(field->particles[i].position, field->origin, width, field->height,
                            size);
    pglDepthMask(1);
    pgluResetTextureState();
}

void drawWrappedParticle(float *position, float *origin, float width, float height, float size)
{
    float x, y, z, delta;
    float span;

    delta = position[0] - origin[0];
    x = origin[0] + particleRemainder(delta, width) - width * 0.5f;
    delta = position[2];
    delta -= origin[2];
    z = origin[2] + particleRemainder(delta, width) - width * 0.5f;

    span = height < width ? height : width;
    delta = position[1] - origin[1];
    y = origin[1] + particleRemainder(delta, span) - span * 0.5f;
    drawParticle(x, y, z, size);
}

void pgluInitFlare(struct PgluFlare *flare, float size, unsigned int color, unsigned int texture)
{
    flare->position[0] = 0.0f;
    flare->position[1] = 0.0f;
    flare->position[2] = 0.0f;
    flare->position[3] = 1.0f;
    flare->size = size;
    flare->color = color | 0xff000000;
    flare->clip = 0;
    flare->texture = texture;
    flare->width = 0;
    flare->height = 0;
}

void pgluProjectFlare(struct PgluFlare *flare, float x, float y, float z)
{
    u_long128 xBits;
    unsigned int yBits;
    unsigned int point;
    unsigned int scratch;

    pgluLoadVuTransform();
    vu0Nop();
    /* Interleave XZ with YW to form (x, y, z, 1) in vf5; clip uses the 0.75 XY scale. */
    EE_VU0_PROJECT_FLARE_VF5(x, y, z, xBits, yBits, point, scratch, flare->position, flare->clip);
}

void pgluDrawFlareMask(unsigned int color, float radius)
{
    unsigned int *packet = (unsigned int *)pglAppendGIFPacket(21);
    u_long128 *out;
    unsigned int bits;
    int i;

    packet[0] = 1;
    packet[1] = PGL_TAG_REGISTERS(1);
    packet[2] = GIF_PACKED_AD;
    packet[3] = 0;
    packet[8] = 18 | 0x8000;
    packet[9] = PGL_TAG_DRAWING(1, PGL_PRIM_TRIANGLE_FAN | PGL_PRIM_TEXELS);
    packet[10] = 0x4;           /* XYZF2 */
    packet[11] = 0;
    packet[4] = color;
    packet[5] = 0;
    packet[6] = GS_REG_RGBAQ;
    packet[7] = 0;

    EE_VU0_FLARE_MASK_INIT(radius, bits, packet + 80, packet + 12);
    out = (u_long128 *)(packet + 16);
    for (i = 15; i >= 0; --i) {
        EE_VU0_FLARE_MASK_STEP(out);
        ++out;
    }
}

void pgluCopyFlareMask(struct PgluFlare *flare, int frame, float radius)
{
    int x0, y0, x1, y1;
    int xOffset, yOffset;
    int vMin = 0, uMin = 0, uMax = 64, vMax = 64;

    pgluResetTextureState();
    pglTexImage(VI_TEX_BASE_LEVEL, frame, PGL_PSMCT32, flare->width);
    pglTexSize(flare->width, flare->height);
    pglTexRegion(0, 0, flare->width);
    pglTexRegion(1, 0, flare->height);
    pglRequestTextureFlush();

    x0 = (int)(flare->position[0] - radius);
    xOffset = flare->width / 2 - 2048;
    x0 += xOffset;
    if (x0 < 0) {
        uMin = -x0;
        x0 = 0;
        if (uMin > 64)
            uMin = 64;
    }
    y0 = (int)(flare->position[1] - radius * 0.5f);
    yOffset = flare->height / 2 - 2048;
    y0 += yOffset;
    if (y0 < 0) {
        vMin = -y0;
        y0 = 0;
        if (vMin > 64)
            vMin = 64;
    }
    x1 = (int)(flare->position[0] + radius);
    xOffset = flare->width / 2 - 2048;
    x1 += xOffset;
    if (x1 > flare->width) {
        uMax -= x1 - flare->width;
        x1 = flare->width;
        if (uMax < 0)
            uMax = 0;
    }
    y1 = (int)(flare->position[1] + radius * 0.5f);
    yOffset = flare->height / 2 - 2048;
    y1 += yOffset;
    if (y1 > flare->height) {
        vMax -= y1 - flare->height;
        y1 = flare->height;
        if (vMax < 0)
            vMax = 0;
    }
    if (x0 < x1 && y0 < y1) {
        pglColorPacked(0xff808080);
        pglTexRect(uMin, vMin, uMax, vMax, x0, y0, x1, y1);
        pglRequestTextureFlush();
    }
    pgluResetTextureState();
}
