/* Double-buffered transient GS texture memory pool with GIF/VIF path synchronization. */
#include "pglu.h"
#include "app_display.h"
#include "pglu_texture.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

/* Allocates the two 64 KiB transient GS texture buffers at fixed addresses if unallocated. */
void TransientTextureBuffers::allocate()
{
    if (!allocated.value) {
        address[0] = g_appDisplay.allocateTextureMemory(0x10000, 0xd8000);
        address[1] = g_appDisplay.allocateTextureMemory(0x10000, 0xe8000);
        allocated.value = 1;
    }
}

/* Frees both transient GS texture buffers when currently allocated. */
void TransientTextureBuffers::release()
{
    if (allocated.value) {
        g_appDisplay.freeTextureMemory(address[0]);
        g_appDisplay.freeTextureMemory(address[1]);
        allocated.value = 0;
    }
}

/* Makes the two paths wait for each other, so that later draws see the upload. */
void TransientTextureBuffers::synchronizePaths()
{
    int saved = pglGetPath();
    pglPath(PGL_GIF_PATH);
    pglAppendInterruptTag(PGL_PATH_SIGNAL | PGL_PATH_WAIT);
    pglPath(PGL_VIF_PATH);
    pglAppendInterruptTag(PGL_PATH_SIGNAL | PGL_PATH_WAIT);
    pglPath(saved);
}

/* Swaps the front and back transient GS buffer addresses and returns the selected address. */
int TransientTextureBuffers::swap()
{
    if (!allocated.value)
        return -1;
    int next = address[0];
    address[0] = address[1];
    address[1] = next;
    return next;
}

/* Swaps buffers, remaps and uploads a TexFile on PATH3, synchronizes GIF/VIF paths, and flushes. */
int TransientTextureBuffers::upload(TexFile *file)
{
    if (!file)
        return -1;
    int next = swap();
    int saved = pglGetPath();
    pgluRemapTextures(file, next);
    pglPath(PGL_GIF_PATH);
    pgluAppendTextureUpload(file->images);
    pglAppendInterruptTag(PGL_PATH_SIGNAL | PGL_PATH_WAIT);
    pglPath(PGL_VIF_PATH);
    pglAppendInterruptTag(PGL_PATH_SIGNAL | PGL_PATH_WAIT);
    pglPath(saved);
    pglRequestTextureFlush();
    return next;
}
