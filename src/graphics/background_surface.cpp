/* Manages rectangular GS surfaces used as frames, depth buffers, and textures. */
#include "pgl.h"
#include "app_display.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

BackgroundSurface::BackgroundSurface()
{
    base = -1;
    fieldMode = 0;
    scanMask = 0;
    displayEnabled = 0;
    viewX = 0;
    viewY = 0;
}

BackgroundSurface::BackgroundSurface(int format, int width, int height)
{
    fieldMode = 0;
    scanMask = 0;
    setFormat(format);
    setSize(width, height);
    viewX = 0;
    viewY = 0;
    allocate();
}

BackgroundSurface::BackgroundSurface(const BackgroundSurface *other, int format)
{
    *this = *other;
    this->format = format;
    allocate();
}

BackgroundSurface::~BackgroundSurface()
{
    if (base >= 0)
        g_appDisplay.freeTextureMemory(base);
}

BackgroundSurface &BackgroundSurface::operator=(const BackgroundSurface &other)
{
    int address = other.base, field = other.fieldMode;
    base = address;
    fieldMode = field;
    int pixelFormat = other.format, mask = other.scanMask;
    format = pixelFormat;
    scanMask = mask;
    int w = other.width, display = other.displayEnabled;
    width = w;
    displayEnabled = display;
    height = other.height;
    viewX = other.viewX;
    viewY = other.viewY;
    viewWidth = other.viewWidth;
    viewHeight = other.viewHeight;
    return *this;
}

void BackgroundSurface::setBase(int address)
{
    base = address;
}

void BackgroundSurface::setSize(int newWidth, int newHeight)
{
    width = newWidth;
    height = newHeight;
    viewWidth = newWidth;
    viewHeight = newHeight;
}

void BackgroundSurface::setFormat(int newFormat)
{
    format = newFormat;
}

void BackgroundSurface::setView(int x, int y, int newWidth, int newHeight)
{
    viewX = x;
    viewY = y;
    viewWidth = newWidth;
    viewHeight = newHeight;
}

void BackgroundSurface::bindAccumFrame()
{
    pglSetAccumFrame(base, format, width, height);
}

void BackgroundSurface::bindDrawFrame()
{
    pglSetDrawFrame(base, format, width, height);
    pglViewport(viewX, viewY, viewWidth, viewHeight);
    if (fieldMode)
        pglField(PGL_FIELD_CURRENT);
    pglScanMask(scanMask != 0);
}

void BackgroundSurface::bindDepthBuffer()
{
    pglDepthBuffer(base, format);
}

void BackgroundSurface::bindTexture()
{
    pglRequestTextureFlush();
    pglTexImage(0, base, format, width);
    pglTexSize(width, height);
    pglTexRegion(0, 0, width);
    pglTexRegion(1, 0, height);
    pglTexParameter(PGL_TEXTURE_WRAP_S, PGL_CLAMP);
    pglTexParameter(PGL_TEXTURE_WRAP_T, PGL_CLAMP);
}

void BackgroundSurface::show()
{
    if (displayEnabled) {
        pglSetDisplayRect(viewX, viewY, viewWidth, viewHeight);
        pglSetDisplayBuffer(base, format, width, height);
    } else {
        pglDisplayMask(0);
    }
}

void BackgroundSurface::applyViewport()
{
    pglViewport(viewX, viewY, viewWidth, viewHeight);
}

/* Counts the pages the surface covers. Only the 32-bit formats get the 2048
   words of a full page; the allocator rounds the result up to its own pages. */
int BackgroundSurface::allocate()
{
    int pageWidth, pageHeight, pageSize;
    switch (format) {
    case PGL_PSMCT32: case PGL_PSMCT24:
    case PGL_PSMT8H: case PGL_PSMT4HL: case PGL_PSMT4HH:
    case PGL_PSMZ32: case PGL_PSMZ24:
        pageWidth = 64;
        pageHeight = 32;
        pageSize = 2048;
        break;
    case PGL_PSMCT16: case PGL_PSMCT16S: case PGL_PSMZ16: case PGL_PSMZ16S:
        pageWidth = 64;
        pageHeight = 64;
        pageSize = 1024;
        break;
    case PGL_PSMT8:
        pageWidth = 128;
        pageHeight = 64;
        pageSize = 512;
        break;
    case PGL_PSMT4:
        pageWidth = 128;
        pageHeight = 128;
        pageSize = 256;
        break;
    default:
        return 0;
    }
    int columns = (width + pageWidth - 1) / pageWidth;
    int rows = (height + pageHeight - 1) / pageHeight;
    return allocate(columns * rows * pageSize);
}

int BackgroundSurface::allocate(int size)
{
    return base = g_appDisplay.allocateTextureMemory(size, 0);
}

void BackgroundSurface::release()
{
    g_appDisplay.freeTextureMemory(base);
}
