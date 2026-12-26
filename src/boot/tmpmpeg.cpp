#include "c_library.h"
#include "cdvd_stream.h"
#include "control.h"
#include "ee_hw_regs.h"
#include "movie_decoder.h"
#include "movie_player.h"
#include "pgl.h"
#include "spu2_remote.h"
#include <eekernel.h>
#include <eeregs.h>
#include <libmpeg.h>
#include <libpad.h>

/* The sizes of the buffers, all taken from one block of memory. */
enum {
    MOVIE_BUFFERS_SIZE = 0xc1ec80,
    MPEG_WORK_SIZE = 0x17bd00,
    AUDIO_BUFFER_SIZE = 0xc000,
    AUDIO_IOP_SIZE = 0x6000,
    VI_BUFFER_BLOCKS = 256,
    VI_BUFFER_BLOCK_SIZE = 2048,
    VI_BUFFER_TAG_SIZE = 16,            /* a DMA tag for each block, and one for the end */
    TIME_STAMP_COUNT = 512,
    PICTURE_COUNT = 5,
    THREAD_STACK_SIZE = 16384,
    READ_SECTORS = 32
};

extern int __defaultTh;                 /* the thread that reads the stream */
extern void *_gp __attribute__((section(".bss")));
extern unsigned char g_moviePadBuffer[];

extern unsigned int (*voBufData)[720 * 480];
extern struct VoTag *voBufTag;
extern u_long128 *viBufTag;
extern unsigned char *mpegWork;
extern unsigned char *defStack;
extern ReadBuf *readBuf;
extern unsigned char *audioBuff;
extern u_long128 *viBufData;
extern unsigned char *videoDecStack;
extern struct ViTimeStamp *timeStamp;

/* The texts are in src/data/movie_messages.c, the two short ones kExprFalse and
   kMsgWakePlayer in src/data/small_race_sound_b.c. */
extern const char kFileTmpmpeg[];
extern const char kExprFalse[], kExprMpeg[], kExprDefaultThread[];
extern const char kExprVoBufData[], kExprVoBufTag[], kExprViBufTag[], kExprMpegWork[];
extern const char kExprDefStack[], kExprReadBuf[], kExprAudioBuff[], kExprViBufData[];
extern const char kExprVideoDecStack[], kExprTimeStamp[];

extern const char kFmtMovieFile[], kMsgMovieVideoOnly[], kMsgMovieWithAudio[];
extern const char kMsgFiniStart[], kFmtFiniState[], kMsgFiniWaitingMainThread[];
extern const char kMsgFiniDeleteSemaphore[], kMsgFiniFreeBuffer[], kMsgFiniDeleteCdvd[];
extern const char kMsgFiniDeleteDisplay[], kMsgFiniEnd[], kMsgMovieDeleted[];
extern const char kMsgWakePlayer[], kFmtMovieCommandRejected[], kFmtMovieCurrentState[];
extern const char kMsgMoviePadOpen[], kFmtMoviePadOpenFailed[], kMsgMovieRenderLoop[];
extern const char kMsgMoviePlayReturn[];
extern const char kFmtBufferAllocFailed[], kFmtBufferAllocated[], kMsgBufferFreed[];
extern const char kFmtDefaultThreadId[], kFmtDecoderThreadId[];

extern const char kMsgPlayLoop[], kFmtLoop1[], kMsgLoopStartFailed[], kFmtLoop2[], kFmtLoop3[];
extern const char kFmtLoop5[], kFmtLoop6[], kFmtLoop7[], kMsgChangeRequestFailed[], kFmtLoop8[];
extern const char kFmtFileChanged[], kFmtLoop9[], kFmtLoop10[];
extern const char kMsgPlayOnce[], kMsgOnceStartFailed[], kMsgMainThreadExit[];
extern const char kMsgVideoEnd[], kMsgKillRequest[];
extern const char kMsgStreamReadEnter[], kFmtStreamReadExit[], kFmtStreamReadError[];
extern const char kMsgYieldEnter[], kMsgYieldExit[], kFmtGetSize[];
extern const char kMsgDemuxEnter[], kMsgDemuxExit[];
extern const char kMsgEnd1[], kMsgEnd2[], kMsgEnd3[], kMsgEnd4[];

/* An assertion of the original; its text names the condition, LINE is where it stood. */
#define MOVIE_ASSERT(condition, text, line) \
    if (!(condition)) \
        pglAssertFailed(text, kFileTmpmpeg, line)

tmpMpeg::tmpMpeg()
{
}

int tmpMpeg::open(const char *name)
{
    if (cdvd->open())
        return 1;
    if (cdvd->search(name, &size)) {
        cdvd->close();
        return 1;
    }
    return 0;
}

int tmpMpeg::init(const char *name, int audio, int priority)
{
    SemaParam sema;

    state = Busy;
    if (allocateBuffers())
        return 1;
    cdvd = new CdvdStream;
    if (open(name)) {
        delete cdvd;
        return 1;
    }
    if (g_movieVerbosity)
        printf(kFmtMovieFile, name, size);
    sema.initCount = 0;
    sema.maxCount = 1;
    startSema = CreateSema(&sema);
    sema.initCount = 0;
    sema.maxCount = 1;
    exitSema = CreateSema(&sema);
    switch (audio) {
    default:
        pglAssertFailed(kExprFalse, kFileTmpmpeg, 181);
    case 0:
        if (g_movieVerbosity)
            printf(kMsgMovieVideoOnly);
        this->audio = 0;
        break;
    case 1:
        if (g_movieVerbosity)
            printf(kMsgMovieWithAudio);
        this->audio = 1;
        break;
    }
    this->priority = priority;
    g_movieThreadPriority = priority;
    return 0;
}

void tmpMpeg::fini()
{
    if (g_movieVerbosity > 80)
        printf(kMsgFiniStart);
    if (state != Finished) {
        printf(kFmtFiniState, state);
        pglAssertFailed(kExprFalse, kFileTmpmpeg, 204);
    }
    if (g_movieVerbosity > 80)
        printf(kMsgFiniWaitingMainThread);
    if (!g_movieForeground)
        WaitSema(exitSema);
    if (g_movieVerbosity > 80)
        printf(kMsgFiniDeleteSemaphore);
    DeleteSema(startSema);
    DeleteSema(exitSema);
    if (g_movieVerbosity > 80)
        printf(kMsgFiniFreeBuffer);
    freeBuffers();
    if (g_movieVerbosity > 80)
        printf(kMsgFiniDeleteCdvd);
    cdvd->close();
    delete cdvd;
    if (g_movieVerbosity > 80)
        printf(kMsgFiniDeleteDisplay);
    display->fini();
    delete display;
    if (g_movieVerbosity > 80)
        printf(kMsgFiniEnd);
}

tmpMpeg::~tmpMpeg()
{
    if (g_movieVerbosity)
        printf(kMsgMovieDeleted);
}

void tmpMpeg::setMode(int mode)
{
    this->mode = mode;
    switch (mode) {
    case Foreground:
        g_movieForeground = 1;
        break;
    case Background:
        g_movieForeground = 0;
        break;
    }
}

void tmpMpeg::wake()
{
    if (g_movieVerbosity > 90)
        printf(kMsgWakePlayer);
    wakeMainThread();
}

int tmpMpeg::command(int command, int argument)
{
    switch (command) {
    case ChangeFile:
        if (state != Playing) {
            if (g_movieVerbosity > 3)
                printf(kFmtMovieCommandRejected, state);
            rejected++;
            return state;
        }
        this->argument = argument;
        state = Changing;
        return 0;
    case Stop:
        if (state != Playing) {
            if (g_movieVerbosity > 3)
                printf(kFmtMovieCommandRejected, state);
            rejected++;
            return state;
        }
        this->argument = argument;
        state = Stopping;
        return 0;
    case QueryState:
        if (g_movieVerbosity > 3)
            printf(kFmtMovieCurrentState, state);
        return state;
    default:
        return -1;
    }
}

void tmpMpeg::play(int repeat)
{
    this->repeat = repeat;
    if (g_movieForeground == 1) {
        int errors = 0;
        printf(kMsgMoviePadOpen);
        scePadInit(0);
        while (!scePadPortOpen(0, 0, (u_long128 *)g_moviePadBuffer)) {
            if (++errors > 50)
                printf(kFmtMoviePadOpenFailed, errors);
            VSync();
        }
    } else {
        printf(kMsgMovieRenderLoop);
    }
    startMainThread();
    WaitSema(startSema);
    if (g_movieForeground == 1)
        WaitSema(exitSema);
    if (g_movieVerbosity >= 10)
        printf(kMsgMoviePlayReturn);
    if (g_movieForeground == 1)
        scePadEnd();
}

int tmpMpeg::allocateBuffers()
{
    unsigned int size = MOVIE_BUFFERS_SIZE;

    memory = (unsigned char *)malloc(size);
    if (!memory) {
        if (g_movieVerbosity)
            printf(kFmtBufferAllocFailed, size);
        return 1;
    }
    memset(memory, 0, size);
    FlushCache(0);
    heap = new pdistd::Allocator(0);
    heap->clear();
    heap->setMemory(memory, size);

    voBufData = (unsigned int (*)[720 * 480])heap->allocate(
        PICTURE_COUNT * sizeof(*g_mpegVoBuf.data), 64);
    MOVIE_ASSERT(voBufData, kExprVoBufData, 370);
    voBufTag = (struct VoTag *)heap->allocate(PICTURE_COUNT * sizeof(*g_mpegVoBuf.tags), 64);
    MOVIE_ASSERT(voBufTag, kExprVoBufTag, 372);
    viBufTag = (u_long128 *)heap->allocate((VI_BUFFER_BLOCKS + 1) * VI_BUFFER_TAG_SIZE, 64);
    MOVIE_ASSERT(viBufTag, kExprViBufTag, 374);
    mpegWork = (unsigned char *)heap->allocate(MPEG_WORK_SIZE, 64);
    MOVIE_ASSERT(mpegWork, kExprMpegWork, 376);
    defStack = (unsigned char *)heap->allocate(THREAD_STACK_SIZE, 64);
    MOVIE_ASSERT(defStack, kExprDefStack, 378);
    readBuf = (ReadBuf *)heap->allocate(sizeof(ReadBuf), 64);
    MOVIE_ASSERT(readBuf, kExprReadBuf, 380);
    audioBuff = (unsigned char *)heap->allocate(AUDIO_BUFFER_SIZE, 64);
    MOVIE_ASSERT(audioBuff, kExprAudioBuff, 382);
    viBufData = (u_long128 *)heap->allocate(VI_BUFFER_BLOCKS * VI_BUFFER_BLOCK_SIZE, 64);
    MOVIE_ASSERT(viBufData, kExprViBufData, 384);
    videoDecStack = (unsigned char *)heap->allocate(THREAD_STACK_SIZE, 64);
    MOVIE_ASSERT(videoDecStack, kExprVideoDecStack, 386);
    timeStamp = (struct ViTimeStamp *)heap->allocate(
        TIME_STAMP_COUNT * sizeof(ViTimeStamp), 16);
    MOVIE_ASSERT(timeStamp, kExprTimeStamp, 388);
    if (g_movieVerbosity)
        printf(kFmtBufferAllocated, memory, size);
    return 0;
}

void tmpMpeg::freeBuffers()
{
    delete heap;
    free(memory);
    if (g_movieVerbosity)
        printf(kMsgBufferFreed);
}

/* Plays the film again and again until it is stopped. A request to change the file goes on
   with the new one. */
static inline void playMovieLoop(tmpMpeg *mpeg)
{
    int done;

    if (g_movieVerbosity >= 10)
        printf(kMsgPlayLoop);
    do {
        if (g_movieVerbosity >= 10)
            printf(kFmtLoop1, mpeg->state);
        if (mpeg->cdvd->start()) {
            if (g_movieVerbosity)
                printf(kMsgLoopStartFailed);
            break;
        }
        if (g_movieVerbosity >= 10)
            printf(kFmtLoop2, mpeg->state);
        mpeg->beginPlayback();
        if (g_movieVerbosity >= 10)
            printf(kFmtLoop3, mpeg->state);
        done = mpeg->playStream(&g_mpegVideoDec, readBuf);
        if (g_movieVerbosity >= 10)
            printf(kFmtLoop5, mpeg->state);
        mpeg->endPlayback();
        if (g_movieVerbosity >= 10)
            printf(kFmtLoop6, mpeg->state);
        if (mpeg->state == tmpMpeg::Changing) {
            if (g_movieVerbosity >= 10)
                printf(kFmtLoop7, mpeg->state);
            if (mpeg->open((const char *)mpeg->argument)) {
                if (g_movieVerbosity)
                    printf(kMsgChangeRequestFailed);
                return;
            }
            if (g_movieVerbosity >= 10)
                printf(kFmtLoop8, mpeg->state);
            if (g_movieVerbosity)
                printf(kFmtFileChanged, (const char *)mpeg->argument);
            done = 0;
        }
        if (g_movieVerbosity >= 10)
            printf(kFmtLoop9, mpeg->state);
    } while (!done);
    if (g_movieVerbosity >= 10)
        printf(kFmtLoop10, mpeg->state);
}

/* Plays the film once. A request to change the file only opens the new one. */
static inline void playMovieOnce(tmpMpeg *mpeg)
{
    if (g_movieVerbosity)
        printf(kMsgPlayOnce);
    if (mpeg->cdvd->start()) {
        if (g_movieVerbosity)
            printf(kMsgOnceStartFailed);
        return;
    }
    mpeg->beginPlayback();
    mpeg->playStream(&g_mpegVideoDec, readBuf);
    mpeg->endPlayback();
    if (mpeg->state == tmpMpeg::Changing) {
        if (mpeg->open((const char *)mpeg->argument)) {
            if (g_movieVerbosity)
                printf(kMsgChangeRequestFailed);
            return;
        }
        if (g_movieVerbosity)
            printf(kFmtFileChanged, (const char *)mpeg->argument);
    }
}

void tmpMpeg::mainThread(tmpMpeg *mpeg)
{
    MOVIE_ASSERT(mpeg, kExprMpeg, 414);
    switch (mpeg->repeat) {
    default:
        pglAssertFailed(kExprFalse, kFileTmpmpeg, 418);
    case Loop:
        playMovieLoop(mpeg);
        break;
    case Once:
        playMovieOnce(mpeg);
        break;
    }
    SignalSema(mpeg->exitSema);
    mpeg->state = Finished;
    if (g_movieVerbosity >= 10)
        printf(kMsgMainThreadExit);
    int id = __defaultTh;
    MOVIE_ASSERT(__defaultTh == GetThreadId(), kExprDefaultThread, 488);
    __defaultTh = 0;
    CancelWakeupThread(id);
    ExitDeleteThread();
}

void tmpMpeg::startMainThread()
{
    ThreadParam thread;

    thread.entry = (void *)mainThread;
    thread.stack = defStack;
    thread.stackSize = THREAD_STACK_SIZE;
    thread.initPriority = priority;
    thread.gpReg = &_gp;
    thread.option = 0;
    __defaultTh = CreateThread(&thread);
    printf(kFmtDefaultThreadId, __defaultTh);
    StartThread(__defaultTh, this);
}

void tmpMpeg::startDecoderThread()
{
    ThreadParam thread;

    thread.entry = (void *)videoDecMain;
    thread.stack = videoDecStack;
    thread.stackSize = THREAD_STACK_SIZE;
    thread.initPriority = priority;
    thread.gpReg = &_gp;
    thread.option = 0;
    g_videoDecThread = CreateThread(&thread);
    printf(kFmtDecoderThreadId, g_videoDecThread);
    StartThread(g_videoDecThread, &g_mpegVideoDec);
}

int tmpMpeg::playStream(VideoDec *decoder, ReadBuf *buf)
{
    unsigned char pad[32];
    unsigned char *dst;
    unsigned int error = 0;
    unsigned char *src;
    int remaining = size;
    int unread = remaining;
    int started = 0;

    if (videoDecGetState(decoder) == VIDEO_DEC_END) {
        if (g_movieVerbosity)
            printf(kMsgVideoEnd);
    }
    state = Playing;
    while (remaining > 4 && videoDecGetState(decoder) != VIDEO_DEC_END) {
        if (error || state == Stopping || state == Changing) {
            if (state == Stopping && g_movieVerbosity >= 10)
                printf(kMsgKillRequest);
            videoDecAbort(&g_mpegVideoDec);
            while (videoDecGetState(decoder) != VIDEO_DEC_END) {
                switch (g_movieForeground) {
                case 1:
                    yieldToDecoderThread();
                    break;
                case 0:
                    SleepThread();
                    break;
                }
            }
            break;
        }

        if (g_movieForeground == 1 && scePadRead(0, 0, pad)) {
            int buttons = 0xffff ^ ((pad[2] << 8) | pad[3]);
            if (buttons & (BUTTON_CIRCLE | BUTTON_CROSS)) {
                state = Stopping;
                videoDecAbort(&g_mpegVideoDec);
            }
        }

        int space = readBufBeginPut(buf, &dst);
        if (unread > 0 && space >= READ_SECTORS * CdvdStream::SECTOR_SIZE) {
            int savedState = state;
            state = Busy;
            if (g_movieVerbosity > 90)
                printf(kMsgStreamReadEnter);
            int nread = sceCdStRead(READ_SECTORS, (unsigned int *)dst, 1, &error);
            if (g_movieVerbosity > 90)
                printf(kFmtStreamReadExit, nread, READ_SECTORS);
            nread *= CdvdStream::SECTOR_SIZE;
            state = savedState;
            if (error && g_movieVerbosity)
                printf(kFmtStreamReadError, error);
            readBufEndPut(buf, nread);
            unread -= nread;
        }

        if (g_movieVerbosity > 90)
            printf(kMsgYieldEnter);
        switch (g_movieForeground) {
        case 1:
            yieldToDecoderThread();
            break;
        case 0:
            SleepThread();
            break;
        }
        if (g_movieVerbosity > 90)
            printf(kMsgYieldExit);
        int size = readBufBeginGet(buf, &src);
        if (g_movieVerbosity > 90)
            printf(kFmtGetSize, size);
        if (size > 0) {
            if (g_movieVerbosity > 90)
                printf(kMsgDemuxEnter);
            int used = sceMpegDemuxPssRing((sceMpeg *)decoder, src, size, buf->data, buf->size);
            if (g_movieVerbosity > 90)
                printf(kMsgDemuxExit);
            readBufEndGet(buf, used);
            remaining -= used;
        }

        if (!started && ((audio && audioDecIsPreset(&g_mpegAudioDec)) || !audio)
            && voBufIsFull(&g_mpegVoBuf)) {
            if (audio)
                audioDecStart(&g_mpegAudioDec);
            started = 1;
            display->start(1);
        }
    }

    if (state == Playing)
        state = Busy;
    if (g_movieVerbosity >= 10)
        printf(kMsgEnd1);
    while (!videoDecFlush(decoder))
        RotateThreadReadyQueue(priority);
    if (g_movieVerbosity >= 10)
        printf(kMsgEnd2);
    while (!videoDecIsFlushed(decoder) && videoDecGetState(decoder) != VIDEO_DEC_END)
        RotateThreadReadyQueue(priority);
    if (g_movieVerbosity >= 10)
        printf(kMsgEnd3);
    display->stop();
    if (audio)
        audioDecReset(&g_mpegAudioDec);
    if (g_movieVerbosity >= 10)
        printf(kMsgEnd4);
    return state != Busy;
}

void tmpMpeg::beginPlayback()
{
    state = Busy;
    if (g_movieForeground == 1) {
        *D_CTRL |= 3;
        *D_STAT = 1 << PGL_CHANNEL_GIF; /* forget an old interrupt of the picture's channel */
    }
    readBufReset(readBuf);
    switch (mode) {
    default:
    case Foreground:
        display = new displayMpegPath3;
        break;
    case Background:
        display = new displayMpegPath2;
        break;
    }
    display->init(720, 240, 0, 0, 720, 240, 720, 480);
    display->clear(0);
    sceMpegInit();
    videoDecCreate(&g_mpegVideoDec, mpegWork, MPEG_WORK_SIZE, viBufData, viBufTag,
                   VI_BUFFER_BLOCKS, timeStamp, TIME_STAMP_COUNT);
    if (g_movieForeground == 1)
        sceSpu2RemoteInit();
    audioDecCreate(&g_mpegAudioDec, audioBuff, AUDIO_BUFFER_SIZE, AUDIO_IOP_SIZE);
    videoDecSetStream(&g_mpegVideoDec, 0, 0, videoCallback, readBuf);
    if (audio)
        videoDecSetStream(&g_mpegVideoDec, 2, 0, pcmCallback, readBuf);
    /* The pictures use the uncached alias; each has display lists for both fields. */
    voBufCreate(&g_mpegVoBuf,
                (unsigned int (*)[720 * 480])EE_UNCACHED(voBufData),
                voBufTag, PICTURE_COUNT);
    for (int i = 0; i < g_mpegVoBuf.capacity; ++i) {
        display->makeTag(g_mpegVoBuf.tags[i].lists[0], ~0u, g_mpegVoBuf.data[i], ~0u, 0);
        display->makeTag(g_mpegVoBuf.tags[i].lists[1], ~0u, g_mpegVoBuf.data[i], ~0u, 1);
    }
    startDecoderThread();
    SignalSema(startSema);
}

void tmpMpeg::endPlayback()
{
    readBufDelete(readBuf);
    voBufDelete(&g_mpegVoBuf);
    audioDecDelete(&g_mpegAudioDec);
}

extern "C" void yieldToMovieThread(int thread, int priority)
{
    if (thread) {
        DI();
        WakeupThread(thread);
        RotateThreadReadyQueue(priority);
        EI();
        SleepThread();
    }
}

extern "C" void yieldToDecoderThread()
{
    yieldToMovieThread(g_videoDecThread, g_movieThreadPriority);
}

extern "C" void yieldToMainThread()
{
    yieldToMovieThread(__defaultTh, g_movieThreadPriority);
}

extern "C" void wakeMovieThread(int thread)
{
    if (thread)
        WakeupThread(thread);
}

extern "C" void wakeMainThread()
{
    wakeMovieThread(__defaultTh);
}

extern "C" void wakeDecoderThread()
{
    wakeMovieThread(g_videoDecThread);
}
