#include "c_library.h"
#include "cdvd_stream.h"
#include "ee_hw_regs.h"
#include "movie_decoder.h"
#include "movie_player.h"
#include "pgl.h"
#include "spu2_remote.h"
#include <eekernel.h>
#include <eeregs.h>
#include <libmpeg.h>
#include <libpad.h>

/* Allocates and drives the threaded PSS reader, MPEG decoder, and display path. */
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
    READ_SECTORS = 32,
    MOVIE_SKIP_BUTTONS = 0x0020 | 0x0040    /* circle | cross */
};

static unsigned char g_moviePadBuffer[256] __attribute__((aligned(64)));

static unsigned int (*voBufData)[720 * 480];
static struct VoTag *voBufTag;
static u_long128 *viBufTag;
static unsigned char *mpegWork;
static unsigned char *defStack;
static ReadBuf *readBuf;
static unsigned char *audioBuff;
static u_long128 *viBufData;
static unsigned char *videoDecStack;
static struct ViTimeStamp *timeStamp;

#define MOVIE_ASSERT(condition, text, line) \
    if (!(condition)) \
        pglAssertFailed(text, "tmpmpeg.cxx", line)

/* Leaves playback state for init and setMode to establish. */
tmpMpeg::tmpMpeg()
{
}

int g_movieVerbosity = 0;

extern "C" {
struct VoBuf g_mpegVoBuf __attribute__((section(".data"), aligned(4))) = { 0 };
struct VideoDec g_mpegVideoDec __attribute__((section(".data"), aligned(8))) = { { 0 } };
AudioDec g_mpegAudioDec __attribute__((section(".data"), aligned(4))) = { 0 };
}

/* Opens CDVD streaming and resolves the requested PSS file. */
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

/* Allocates movie resources, opens the file, and configures audio and thread priority. */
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
        printf("bit stream file \"%s\" %d byte\n", name, size);
    sema.initCount = 0;
    sema.maxCount = 1;
    startSema = CreateSema(&sema);
    sema.initCount = 0;
    sema.maxCount = 1;
    exitSema = CreateSema(&sema);
    switch (audio) {
    default:
        pglAssertFailed("0", "tmpmpeg.cxx", 181);
    case 0:
        if (g_movieVerbosity)
            printf("video only\n");
        this->audio = 0;
        break;
    case 1:
        if (g_movieVerbosity)
            printf("with audio\n");
        this->audio = 1;
        break;
    }
    this->priority = priority;
    g_movieThreadPriority = priority;
    return 0;
}

/* Waits for playback shutdown and releases semaphores, buffers, CDVD, and display state. */
void tmpMpeg::fini()
{
    if (g_movieVerbosity > 80)
        printf("tmpMpeg::fini start\n");
    if (state != Finished) {
        printf("fini state=%d\n", state);
        pglAssertFailed("0", "tmpmpeg.cxx", 204);
    }
    if (g_movieVerbosity > 80)
        printf("tmpMpeg::fini waiting main thread exiting.\n");
    if (!g_movieForeground)
        WaitSema(exitSema);
    if (g_movieVerbosity > 80)
        printf("tmpMpeg::fini delete semaphore.\n");
    DeleteSema(startSema);
    DeleteSema(exitSema);
    if (g_movieVerbosity > 80)
        printf("tmpMpeg::fini freeing big buffer.\n");
    freeBuffers();
    if (g_movieVerbosity > 80)
        printf("tmpMpeg::fini delete CDVD staff.\n");
    cdvd->close();
    delete cdvd;
    if (g_movieVerbosity > 80)
        printf("tmpMpeg::fini delete Display staff.\n");
    display->fini();
    delete display;
    if (g_movieVerbosity > 80)
        printf("tmpMpeg::fini end\n");
}

/* Logs destruction; owned playback resources are released by fini. */
tmpMpeg::~tmpMpeg()
{
    if (g_movieVerbosity)
        printf("tmpMpeg deleted\n");
}

/* Selects foreground or menu-background playback behavior. */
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

/* Wakes the main movie thread. */
void tmpMpeg::wake()
{
    if (g_movieVerbosity > 90)
        printf("h\n");
    wakeMainThread();
}

/* Accepts file-change, stop, and state-query requests in the playing state. */
int tmpMpeg::command(int command, int argument)
{
    switch (command) {
    case ChangeFile:
        if (state != Playing) {
            if (g_movieVerbosity > 3)
                printf("command rejected. current state=%d\n", state);
            rejected++;
            return state;
        }
        this->argument = argument;
        state = Changing;
        return 0;
    case Stop:
        if (state != Playing) {
            if (g_movieVerbosity > 3)
                printf("command rejected. current state=%d\n", state);
            rejected++;
            return state;
        }
        this->argument = argument;
        state = Stopping;
        return 0;
    case QueryState:
        if (g_movieVerbosity > 3)
            printf("current state=%d\n", state);
        return state;
    default:
        return -1;
    }
}

/* Opens the foreground pad when needed, starts playback, and waits for completion. */
void tmpMpeg::play(int repeat)
{
    this->repeat = repeat;
    if (g_movieForeground == 1) {
        int errors = 0;
        printf("pad open\n");
        scePadInit(0);
        while (!scePadPortOpen(0, 0, (u_long128 *)g_moviePadBuffer)) {
            if (++errors > 50)
                printf("pad open failed errcnt=%d\n", errors);
            VSync();
        }
    } else {
        printf("render loop\n");
    }
    startMainThread();
    WaitSema(startSema);
    if (g_movieForeground == 1)
        WaitSema(exitSema);
    if (g_movieVerbosity >= 10)
        printf("play return\n");
    if (g_movieForeground == 1)
        scePadEnd();
}

/* Allocates and partitions the shared movie memory block for all decoder rings. */
int tmpMpeg::allocateBuffers()
{
    unsigned int size = MOVIE_BUFFERS_SIZE;

    memory = (unsigned char *)malloc(size);
    if (!memory) {
        if (g_movieVerbosity)
            printf("buffer_alloc: can't allocate memory. (%dbyte)\n", size);
        return 1;
    }
    memset(memory, 0, size);
    FlushCache(0);
    heap = new pdistd::Allocator(0);
    heap->clear();
    heap->setMemory(memory, size);

    voBufData = (unsigned int (*)[720 * 480])heap->allocate(
        PICTURE_COUNT * sizeof(*g_mpegVoBuf.data), 64);
    MOVIE_ASSERT(voBufData, "voBufData", 370);
    voBufTag = (struct VoTag *)heap->allocate(PICTURE_COUNT * sizeof(*g_mpegVoBuf.tags), 64);
    MOVIE_ASSERT(voBufTag, "voBufTag", 372);
    viBufTag = (u_long128 *)heap->allocate((VI_BUFFER_BLOCKS + 1) * VI_BUFFER_TAG_SIZE, 64);
    MOVIE_ASSERT(viBufTag, "viBufTag", 374);
    mpegWork = (unsigned char *)heap->allocate(MPEG_WORK_SIZE, 64);
    MOVIE_ASSERT(mpegWork, "mpegWork", 376);
    defStack = (unsigned char *)heap->allocate(THREAD_STACK_SIZE, 64);
    MOVIE_ASSERT(defStack, "defStack", 378);
    readBuf = (ReadBuf *)heap->allocate(sizeof(ReadBuf), 64);
    MOVIE_ASSERT(readBuf, "readBuf", 380);
    audioBuff = (unsigned char *)heap->allocate(AUDIO_BUFFER_SIZE, 64);
    MOVIE_ASSERT(audioBuff, "audioBuff", 382);
    viBufData = (u_long128 *)heap->allocate(VI_BUFFER_BLOCKS * VI_BUFFER_BLOCK_SIZE, 64);
    MOVIE_ASSERT(viBufData, "viBufData", 384);
    videoDecStack = (unsigned char *)heap->allocate(THREAD_STACK_SIZE, 64);
    MOVIE_ASSERT(videoDecStack, "videoDecStack", 386);
    timeStamp = (struct ViTimeStamp *)heap->allocate(
        TIME_STAMP_COUNT * sizeof(ViTimeStamp), 16);
    MOVIE_ASSERT(timeStamp, "timeStamp", 388);
    if (g_movieVerbosity)
        printf("buffer_allocate: 0x%08x+%#x\n", memory, size);
    return 0;
}

/* Releases the shared movie memory block and its allocator. */
void tmpMpeg::freeBuffers()
{
    delete heap;
    free(memory);
    if (g_movieVerbosity)
        printf("buffer_deallocate: free\n");
}

/* Repeats playback until stopped, reopening the file after a change request. */
static inline void playMovieLoop(tmpMpeg *mpeg)
{
    int done;

    if (g_movieVerbosity >= 10)
        printf("play loop\n");
    do {
        if (g_movieVerbosity >= 10)
            printf("loop1 %d\n", mpeg->state);
        if (mpeg->cdvd->start()) {
            if (g_movieVerbosity)
                printf("movie: cdvd start failed.\n");
            break;
        }
        if (g_movieVerbosity >= 10)
            printf("loop2 %d\n", mpeg->state);
        mpeg->beginPlayback();
        if (g_movieVerbosity >= 10)
            printf("loop3 %d\n", mpeg->state);
        done = mpeg->playStream(&g_mpegVideoDec, readBuf);
        if (g_movieVerbosity >= 10)
            printf("loop5 %d\n", mpeg->state);
        mpeg->endPlayback();
        if (g_movieVerbosity >= 10)
            printf("loop6 %d\n", mpeg->state);
        if (mpeg->state == tmpMpeg::Changing) {
            if (g_movieVerbosity >= 10)
                printf("loop7 %d\n", mpeg->state);
            if (mpeg->open((const char *)mpeg->argument)) {
                if (g_movieVerbosity)
                    printf("change request failed.\n");
                return;
            }
            if (g_movieVerbosity >= 10)
                printf("loop8 %d\n", mpeg->state);
            if (g_movieVerbosity)
                printf("file changed to %s\n", (const char *)mpeg->argument);
            done = 0;
        }
        if (g_movieVerbosity >= 10)
            printf("loop9 %d\n", mpeg->state);
    } while (!done);
    if (g_movieVerbosity >= 10)
        printf("loop10 %d\n", mpeg->state);
}

/* Plays one stream and opens a requested replacement after it ends. */
static inline void playMovieOnce(tmpMpeg *mpeg)
{
    if (g_movieVerbosity)
        printf("play once\n");
    if (mpeg->cdvd->start()) {
        if (g_movieVerbosity)
            printf("movie: cdvd start failed\n");
        return;
    }
    mpeg->beginPlayback();
    mpeg->playStream(&g_mpegVideoDec, readBuf);
    mpeg->endPlayback();
    if (mpeg->state == tmpMpeg::Changing) {
        if (mpeg->open((const char *)mpeg->argument)) {
            if (g_movieVerbosity)
                printf("change request failed.\n");
            return;
        }
        if (g_movieVerbosity)
            printf("file changed to %s\n", (const char *)mpeg->argument);
    }
}

/* Runs the selected repeat policy, signals completion, and exits the main thread. */
void tmpMpeg::mainThread(tmpMpeg *mpeg)
{
    MOVIE_ASSERT(mpeg, "mpeg", 414);
    switch (mpeg->repeat) {
    default:
        pglAssertFailed("0", "tmpmpeg.cxx", 418);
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
        printf("mpeg main thread die\n");
    int id = __defaultTh;
    MOVIE_ASSERT(__defaultTh == GetThreadId(), "__defaultTh == GetThreadId()", 488);
    __defaultTh = 0;
    CancelWakeupThread(id);
    ExitDeleteThread();
}

/* Creates and starts the movie control thread on the shared stack. */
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
    printf("default thread id=%d\n", __defaultTh);
    StartThread(__defaultTh, this);
}

/* Creates and starts the MPEG decoder thread on the decoder stack. */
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
    printf("decoder thread id=%d\n", g_videoDecThread);
    StartThread(g_videoDecThread, &g_mpegVideoDec);
}

/* Feeds the decoder from CDVD, handles skip and command requests, and flushes output. */
int tmpMpeg::playStream(VideoDec *decoder, ReadBuf *buf)
{
    unsigned char pad[32];
    unsigned char *destination;
    unsigned int error = 0;
    unsigned char *src;
    int remaining = size;
    int unread = remaining;
    int started = 0;

    if (videoDecGetState(decoder) == VIDEO_DEC_END) {
        if (g_movieVerbosity)
            printf("video end\n");
    }
    state = Playing;
    while (remaining > 4 && videoDecGetState(decoder) != VIDEO_DEC_END) {
        if (error || state == Stopping || state == Changing) {
            if (state == Stopping && g_movieVerbosity >= 10)
                printf("kill request. aborting decoder...\n");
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
            if (buttons & MOVIE_SKIP_BUTTONS) {
                state = Stopping;
                videoDecAbort(&g_mpegVideoDec);
            }
        }

        int space = readBufBeginPut(buf, &destination);
        if (unread > 0 && space >= READ_SECTORS * CdvdStream::SECTOR_SIZE) {
            int savedState = state;
            state = Busy;
            if (g_movieVerbosity > 90)
                printf("StRead\t<=\n");
            int nread = sceCdStRead(READ_SECTORS, (unsigned int *)destination, 1, &error);
            if (g_movieVerbosity > 90)
                printf("StRead\t=> %d block(%d)\n", nread, READ_SECTORS);
            nread *= CdvdStream::SECTOR_SIZE;
            state = savedState;
            if (error && g_movieVerbosity)
                printf("WARNING: sceCdStRead error(%d)", error);
            readBufEndPut(buf, nread);
            unread -= nread;
        }

        if (g_movieVerbosity > 90)
            printf("*\n");
        switch (g_movieForeground) {
        case 1:
            yieldToDecoderThread();
            break;
        case 0:
            SleepThread();
            break;
        }
        if (g_movieVerbosity > 90)
            printf("+\n");
        int size = readBufBeginGet(buf, &src);
        if (g_movieVerbosity > 90)
            printf("getsize=%d\n", size);
        if (size > 0) {
            if (g_movieVerbosity > 90)
                printf("demux<=");
            int used = sceMpegDemuxPssRing((sceMpeg *)decoder, src, size, buf->data, buf->size);
            if (g_movieVerbosity > 90)
                printf("demux=>");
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
        printf("end1\n");
    while (!videoDecFlush(decoder))
        RotateThreadReadyQueue(priority);
    if (g_movieVerbosity >= 10)
        printf("end2\n");
    while (!videoDecIsFlushed(decoder) && videoDecGetState(decoder) != VIDEO_DEC_END)
        RotateThreadReadyQueue(priority);
    if (g_movieVerbosity >= 10)
        printf("end3\n");
    display->stop();
    if (audio)
        audioDecReset(&g_mpegAudioDec);
    if (g_movieVerbosity >= 10)
        printf("end4\n");
    return state != Busy;
}

/* Creates the display and decoder pipeline, then starts the decoder thread. */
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

/* Deletes the read, picture, and audio decoder rings for one stream. */
void tmpMpeg::endPlayback()
{
    readBufDelete(readBuf);
    voBufDelete(&g_mpegVoBuf);
    audioDecDelete(&g_mpegAudioDec);
}

/* Wakes the selected movie thread, yields at its priority, and sleeps the caller. */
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

/* Yields the main thread to the decoder thread. */
extern "C" void yieldToDecoderThread()
{
    yieldToMovieThread(g_videoDecThread, g_movieThreadPriority);
}

/* Yields the decoder thread to the main movie thread. */
extern "C" void yieldToMainThread()
{
    yieldToMovieThread(__defaultTh, g_movieThreadPriority);
}

/* Wakes a movie thread when its kernel thread ID is valid. */
extern "C" void wakeMovieThread(int thread)
{
    if (thread)
        WakeupThread(thread);
}

/* Wakes the main movie thread. */
extern "C" void wakeMainThread()
{
    wakeMovieThread(__defaultTh);
}

/* Wakes the decoder thread. */
extern "C" void wakeDecoderThread()
{
    wakeMovieThread(g_videoDecThread);
}

extern "C" int g_movieForeground = 0;
extern "C" int __defaultTh = 0;
extern "C" int g_videoDecThread = 0;
int g_movieThreadPriority = 0;
