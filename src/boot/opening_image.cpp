#include "app_display.h"
#include "c_library.h"
#include "ee_fpu.h"
#include "game_object.h"
#include "literals.h"
#include "pglu.h"
#include "type_info.h"
#include "volume.h"
#define __EMBEDDED_CXX__
#include <new>

void OpeningImage::update()
{
    if (pglGetField() == PGL_FIELD_ODD) {
        if (remaining || handover == HANDOVER_DONE)
            return;
        handover = HANDOVER_DONE;
        setFrameObject(next);
        if (threadId != -1)
            WakeupThread(threadId);
    }
    if (remaining) {
        --remaining;
        ++elapsed;
        float in = elapsed * g_litSecondsPerFrame;
        float out = remaining * g_litSecondsPerFrame;
        intensity = maxFloat(minFloat(minFloat(in * 2.0f, out * 2.0f), 1.0f), 0.0f);
    }
}

void OpeningImage::draw(BackgroundSurface *surface)
{
    int address = g_appDisplay.allocateTextureMemory(image->blockCount << 6, 0);
    pgluRemapTextures(image, address);
    pgluAppendTextureUpload(image->images);
    pglRequestTextureFlush();
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    surface->bindDrawFrame();
    pglField(PGL_FIELD_CURRENT);
    pglClearColorPacked(0);
    pglClear(PGL_COLOR_BUFFER);
    pgluSetTextureRegisters(&image->textures[index]);
    Texture *texture = &image->textures[index];
    unsigned long bounds = texture->clamp;
    int width = ((bounds >> 14) & 1023) + 1;
    int height = ((bounds >> 34) & 1023) + 1;
    int x = (640 - width) >> 1;
    int y = (448 - height) >> 1;
    pglColor3f(intensity, intensity, intensity);
    pglTexRect(x, y, x + width, y + height, 0, 0, width, height);
    g_appDisplay.freeTextureMemory(address);
}

void playOpeningImages()
{
    TexFile *image = (TexFile *)loadVolumeFile("opening/logo.img", 0, 0);
    pgluMapTexFile(image);
    OpeningImage first(image, 0);
    OpeningImage second(image, 1);
    first.setTime(0, 90);
    second.setTime(0, 120);
    first.chain(&second);
    second.chain(0);
    second.waitForEnd();
    setFrameObject(&first);
    SleepThread();
    free(image);
}

/* The compiler's copies of the inline members. */

extern "C" int chainOpeningImage(OpeningImage *image, OpeningImage *next)
    __asm__("chain__12OpeningImageP12OpeningImage");
extern "C" void waitForOpeningImage(OpeningImage *image) __asm__("waitForEnd__12OpeningImage");
extern "C" void setOpeningImageTime(OpeningImage *image, int elapsed, int remaining)
    __asm__("setTime__12OpeningImageii");
extern "C" void destroyOpeningImage(OpeningImage *image, int flags) __asm__("_$_12OpeningImage");
extern "C" OpeningImage *constructOpeningImage(OpeningImage *image, TexFile *file, int index)
    __asm__("__12OpeningImageP7TexFilei");
extern const char kOpeningImageVtable[] __asm__("_vt$12OpeningImage");

extern "C" int chainOpeningImage(OpeningImage *image, OpeningImage *next)
{
    return image->chain(next);
}

extern "C" void waitForOpeningImage(OpeningImage *image)
{
    image->waitForEnd();
}

extern "C" void setOpeningImageTime(OpeningImage *image, int elapsed, int remaining)
{
    image->setTime(elapsed, remaining);
}

extern "C" void destroyOpeningImage(OpeningImage *image, int flags)
{
    *(const char **)image = kOpeningImageVtable;
    destroyGameObject(image, flags);
}

extern "C" OpeningImage *constructOpeningImage(OpeningImage *image, TexFile *file, int index)
{
    return new (image) OpeningImage(file, index);
}

extern const char g_openingImageTypeName[];

extern "C" int *getOpeningImageTypeInfo()
{
    if (!__ti12OpeningImage[0]) {
        getGameObjectTypeInfo();
        __rtti_si(__ti12OpeningImage, g_openingImageTypeName, (const std::type_info *)__ti10GameObject);
    }
    return __ti12OpeningImage;
}
