/* Controls the display mode, double-buffered surfaces, and first-fit GS memory runs. */
#include "pgl.h"
#include "app_display.h"
#include "vtable.h"
#include <eekernel.h>

EMIT_HEADER_STRINGS;

AppDisplay g_appDisplay;

inline void FrameBuffers::reset()
{
    current = 0;
}

void AppDisplay::setMode(int newInterlace, int newMode, int newFrame)
{
    interlace = newInterlace;
    mode = newMode;
    frame = newFrame;
    pglSyncFrames(1);
    pglDisplayMode(newInterlace, newMode, newFrame);
    pglDisplayMask(0);
    BackgroundSurface &front = frames.front();
    BackgroundSurface &back = frames.back();
    front.displayEnabled = 0;
    back.displayEnabled = 0;
}

void AppDisplay::setSize(int newWidth, int newHeight)
{
    width = newWidth;
    height = newHeight;
    pglSetScreenSize(newWidth, newHeight);
}

void AppDisplay::initialize()
{
    setMode(PGL_INTERLACED, PGL_NTSC, PGL_FRAME_MODE);
    setSize(640, 448);
    for (int i = 0; i < PageCount; ++i)
        pages[i] = FreePage;

    FrameBuffers &buffers = frames;
    buffers.current = 0;
    buffers.front().allocate(0x28000);
    buffers.front().setFormat(PGL_PSMCT32);
    buffers.front().setSize(640, 224);
    BackgroundSurface &front = buffers.front();
    BackgroundSurface &back = buffers.back();
    front.fieldMode = 1;
    front.scanMask = 0;
    back.allocate(0x28000);
    buffers.back().setFormat(PGL_PSMCT32);
    buffers.back().setSize(640, 224);
    BackgroundSurface &last = buffers.back();
    last.fieldMode = 1;
    last.scanMask = 0;
}

void AppDisplay::shutdown()
{
    pglSyncFrames(1);
    pglDisplayMask(0);
}

void AppDisplay::reset()
{
    initialize();
}

/* Each occupied page records the first page of its allocation. */
int AppDisplay::allocateTextureMemory(int size, unsigned int start)
{
    int count = (size + PageWords - 1) / PageWords;
    int first = start >> 15;
    int address = -1;
    DI();
    for (; first + count <= PageCount; ++first) {
        int i;
        for (i = 0; i < count; ++i)
            if (pages[first + i] != FreePage)
                break;
        if (i == count) {
            for (i = 0; i < count; ++i)
                pages[first + i] = first;
            address = first * PageWords;
            break;
        }
    }
    EI();
    return address;
}

void AppDisplay::freeTextureMemory(unsigned int address)
{
    int first = address >> 15;
    DI();
    for (int i = first; pages[i] == first; ++i)
        pages[i] = FreePage;
    EI();
}
