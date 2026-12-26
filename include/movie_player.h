#ifndef MOVIE_PLAYER_H
#define MOVIE_PLAYER_H

/* The data units hold the virtual tables of these classes. */
#pragma interface

#include "movie_decoder.h"
#include "pdistd.h"

class CdvdStream;

/* Where the decoded pictures go. */
class displayMpeg {
public:
    /* x, y, w and h place the picture on the screen; the image size is the size of
       the picture the display list is made for. */
    virtual int init(int width, int height, int x, int y, int w, int h,
                     int imageWidth, int imageHeight) = 0;
    virtual int fini() = 0;
    virtual int makeTag(void *base, unsigned int size, void *image, unsigned int imageSize,
                        int field) = 0;
    virtual unsigned int *getPicture() = 0;
    virtual void releasePicture() = 0;
    virtual void start(int field) = 0;
    virtual void stop() = 0;
    virtual void clear(unsigned int color) = 0;
};

/* Shows the pictures itself: the interrupt handlers send the display list of a
   picture through GIF path 3, one field at a time. */
class displayMpegPath3 : public displayMpeg {
public:
    virtual int init(int width, int height, int x, int y, int w, int h,
                     int imageWidth, int imageHeight);
    virtual int fini();
    virtual int makeTag(void *base, unsigned int size, void *image, unsigned int imageSize,
                        int field);
    virtual unsigned int *getPicture();
    virtual void releasePicture();
    virtual void start(int field);
    virtual void stop();
    virtual void clear(unsigned int color);

    int width, height;
    int x, y, w, h, imageWidth, imageHeight;
    int vsyncHandler, dmaHandler;
    int frame[2], alignedWidth, alignedHeight;
    volatile int missed;                /* frames without a picture, never read */
    volatile int pending, active;
};

/* Leaves the pictures to the menu, which uploads them as a texture. */
class displayMpegPath2 : public displayMpeg {
public:
    virtual int init(int width, int height, int x, int y, int w, int h,
                     int imageWidth, int imageHeight);
    virtual int fini();
    virtual int makeTag(void *base, unsigned int size, void *image, unsigned int imageSize,
                        int field);
    virtual unsigned int *getPicture();
    virtual void releasePicture();
    virtual void start(int field);
    virtual void stop();
    virtual void clear(unsigned int color);
};

/* Plays a .PSS file with two threads of its own: one reads and splits the stream,
   the other decodes the pictures. */
class tmpMpeg {
public:
    enum Mode { Foreground, Background };
    enum Repeat { Loop, Once };
    enum Command { ChangeFile, Stop, QueryState };
    enum State { Busy = 1, Changing, Playing, Stopping, Finished };

    tmpMpeg();
    ~tmpMpeg();

    int open(const char *name);
    int init(const char *name, int audio, int priority);
    void fini();
    void setMode(int mode);
    void wake();
    int command(int command, int argument);
    void play(int repeat);

    int allocateBuffers();
    void freeBuffers();
    static void mainThread(tmpMpeg *mpeg);
    void startMainThread();
    void startDecoderThread();
    int playStream(VideoDec *decoder, ReadBuf *buf);
    void beginPlayback();
    void endPlayback();

    pdistd::Allocator *heap;
    unsigned char *memory;
    int mode;
    int startSema, exitSema;
    CdvdStream *cdvd;
    int priority, size;
    displayMpeg *display;
    int audio, repeat;
    int state, argument, rejected;
};

/* Hand the processor to the other movie thread and sleep until it wakes this one. */
extern "C" void yieldToMovieThread(int thread, int priority);
extern "C" void yieldToDecoderThread();
extern "C" void wakeMovieThread(int thread);
extern "C" void wakeDecoderThread();

/* attract_movie.cpp: plays the film at the start of the demo and returns when it is over. */
extern "C" void playAttractMovie();

extern int g_movieVerbosity;
extern int g_movieThreadPriority;

#endif
