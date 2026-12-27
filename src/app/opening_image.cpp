/* Opening splash image fade-in/out frame object and logo playback sequence. */
#pragma implementation "opening_image.h"

#include "app_display.h"
#include "c_library.h"
#include "ee_fpu.h"
#include "opening_image.h"
#include "pglu.h"
#include "volume.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

/* Advances fade-in/fade-out intensity and hands control to the chained image on completion. */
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
        float in = elapsed * 0.016666666f;
        float out = remaining * 0.016666666f;
        intensity = maxFloat(minFloat(minFloat(in * 2.0f, out * 2.0f), 1.0f), 0.0f);
    }
}

/* Uploads the logo texture, clears the frame, and draws the centered faded splash image. */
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

/* Loads opening/logo.img, chains two timed OpeningImage objects, and sleeps until completion. */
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
