#include "pglu.h"
#include "app_display.h"
#include "pglu_texture.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

void TransientTextureBuffers::allocate()
{
    if (!allocated.value) {
        address[0] = g_appDisplay.allocateTextureMemory(0x10000, 0xd8000);
        address[1] = g_appDisplay.allocateTextureMemory(0x10000, 0xe8000);
        allocated.value = 1;
    }
}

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

int TransientTextureBuffers::swap()
{
    if (!allocated.value)
        return -1;
    int next = address[0];
    address[0] = address[1];
    address[1] = next;
    return next;
}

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
