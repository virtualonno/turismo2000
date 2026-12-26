#ifndef APP_DISPLAY_H
#define APP_DISPLAY_H

#include "background_surface.h"

struct TexFile;

/* The two frame buffers that are drawn to and shown in turn. */
class FrameBuffers {
public:
    BackgroundSurface buffer[2];
    int current;

    FrameBuffers() { reset(); }
    void reset();
    BackgroundSurface &front() { return buffer[current]; }
    BackgroundSurface &back() { return buffer[1 - current]; }
};

/* Two GS buffers for textures that are uploaded again in every frame. The one
   that was filled last may still be in use, so uploads alternate. */
struct TransientTextureBuffers {
    struct Flag {
        int value;
        Flag() { value = 0; }
    };

    int address[2];
    Flag allocated;

    void allocate();
    void release();
    void synchronizePaths();
    int swap();
    int upload(TexFile *file);
};

/* Display mode, frame buffers and the allocator for GS memory. */
struct AppDisplay {
    enum { PageCount = 32, PageWords = 32768, FreePage = 0xff };

    int interlace, mode, frame;
    int width, height;
    unsigned char pages[PageCount];     /* first page of the allocation that holds the page */
    FrameBuffers frames;
    char unused144[48];
    TransientTextureBuffers unused192;
    TransientTextureBuffers transientTextures;

    void setMode(int newInterlace, int newMode, int newFrame);
    void setSize(int newWidth, int newHeight);
    void initialize();
    static void shutdown();
    void reset();
    /* Addresses and sizes are in words. Returns -1 when no gap is large enough. */
    int allocateTextureMemory(int size, unsigned int start);
    void freeTextureMemory(unsigned int address);
};

extern AppDisplay g_appDisplay;

#endif
