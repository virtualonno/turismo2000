/* MPEG path-3 display timing, DMA setup, and field presentation. */
#include "c_library.h"
#include "ee_hw_regs.h"
#include "ee_kernel_calls.h"
#include "movie_player.h"
#include "pgl_context.h"
#include <eekernel.h>
#include <eeregs.h>

enum { DISPLAY_LIST_SIZE = 2048 };

static int g_movieDisplayVerbosity = 1;
static unsigned char g_movieDisplayList[8192] __attribute__((aligned(64)));
static displayMpegPath3 *g_activeMovieDisplay = 0;

/* Movie VSync handler for alternating GIF field DMA. */
extern "C" int handleMovieVblank(int channel)
{
    displayMpegPath3 *display = g_activeMovieDisplay;
    if (display->active) {
        const u_long csr = *(const u_long *)GS_CSR;
        int field = (csr >> GS_CSR_FIELD_O) & 1;
        VoTag *picture = voBufGetTag(&g_mpegVoBuf);
        if (!picture) {
            ++display->missed;
        } else if (!field) {
            if (picture->fields == 2) {
                pglSetDisplayBuffer(display->frame[0], PGL_PSMCT32, display->alignedWidth,
                                    display->alignedHeight);
                pglSendDmaChain(PGL_CHANNEL_GIF,
                                (const struct PglDmaTag *)EE_PHYSICAL(picture->lists[1]));
                picture->fields = 1;
            }
        } else if (picture->fields == 1) {
            pglSetDisplayBuffer(display->frame[1], PGL_PSMCT32, display->alignedWidth,
                                display->alignedHeight);
            pglSendDmaChain(PGL_CHANNEL_GIF,
                            (const struct PglDmaTag *)EE_PHYSICAL(picture->lists[0]));
            picture->fields = 0;
            display->pending = 1;
        }
    }
    EI();
    return 0;
}

/* Release a movie picture after its pending field DMA completes. */
extern "C" int handleMovieDmaDone(int channel)
{
    displayMpegPath3 *display = g_activeMovieDisplay;

    if (display->active && display->pending) {
        voBufDecCount(&g_mpegVoBuf);
        display->pending = 0;
    }
    EI();
    return 0;
}

/* Return the next decoded movie picture's output data. */
unsigned int *displayMpegPath3::getPicture()
{
    return voBufGetOutputData(&g_mpegVoBuf);
}

/* Release the current decoded movie picture. */
void displayMpegPath3::releasePicture()
{
    voBufDecCount(&g_mpegVoBuf);
}

/* Initialize frame storage, GS state, and movie interrupt handlers. */
int displayMpegPath3::init(int width, int height, int x, int y, int w, int h,
                           int imageWidth, int imageHeight)
{
    int aw = (width + 63) & ~63;
    int ah = (height + 31) & ~31;
    active = 0;
    pending = 0;
    frame[0] = 0;
    frame[1] = aw * ah >> 11;
    this->imageWidth = imageWidth;
    this->imageHeight = imageHeight;
    this->x = x;
    this->y = y;
    this->w = w;
    this->h = h;
    this->width = width;
    this->height = height;
    alignedWidth = aw;
    alignedHeight = ah;
    pglDisable(PGL_VIF_PATH);
    pglEnable(PGL_GIF_PATH);
    pglPath(PGL_GIF_PATH);
    pglDMABuffer((PglPacket *)EE_UNCACHED(g_movieDisplayList), DISPLAY_LIST_SIZE);
    pglNewFrame();
    PglPacket *p = pglAppendPacket(4);
    PGL_PUT(p, GIF_PACKED_AD, PGL_WRITES_TAG(3));
    PGL_PUT(p, GS_REG_PRMODECONT, 1);
    PGL_PUT(p, GS_REG_FRAME, ((long)alignedWidth >> 6) << 16);
    PGL_PUT(p, GS_REG_SCISSOR,
            ((unsigned long)(this->width - 1) << 16) |
            ((unsigned long)(2 * alignedHeight + 3 * this->height) << 48));
    pglEndFrame();
    pglExecute(0);
    g_activeMovieDisplay = this;
    DI();
    vsyncHandler = AddIntcHandler(EE_INTERRUPT_VBLANK, handleMovieVblank, 0);
    if (vsyncHandler == -1) {
        if (g_movieDisplayVerbosity)
            printf("disp_start: can't establish interrupt for VSync\n");
    } else {
        EnableIntc(EE_INTERRUPT_VBLANK);
        dmaHandler = AddDmacHandler(PGL_CHANNEL_GIF, handleMovieDmaDone, 0);
        if (dmaHandler == -1) {
            if (g_movieDisplayVerbosity)
                printf("disp_start: can't establish interrupt for DMA Controller (to GIF)\n");
        } else
            EnableDmac(PGL_CHANNEL_GIF);
    }
    EI();
}

/* Stop movie display output and remove its interrupt handlers. */
int displayMpegPath3::fini()
{
    clear(0);
    pglEnable(PGL_VIF_PATH);
    DI();
    RemoveDmacHandler(PGL_CHANNEL_GIF, dmaHandler);
    RemoveIntcHandler(EE_INTERRUPT_VBLANK, vsyncHandler);
    EI();
}

/* Build the GIF DMA tags for one decoded movie image. */
int displayMpegPath3::makeTag(void *base, unsigned int size, void *image, unsigned int, int field)
{
    unsigned int bytes;
    beginDisplayTags((unsigned int)base, size);
    makeDisplayTags(field, (unsigned int *)image, width, height, x, y, w, h,
                    imageWidth, imageHeight);
    int result = endDisplayTags(&bytes);
    if (result) {
        if (g_movieDisplayVerbosity)
            printf("disp_basetag_setup: DMA buffer insufficient. %d > %d (byte)\n", bytes, size);
    } else if (g_movieDisplayVerbosity)
        printf("disp_basetag_setup: setuped DMA tag %d byte (%d tags)\n", bytes, bytes / 16);
    return result;
}

/* Clear the active movie frame and present it. */
void displayMpegPath3::clear(unsigned int color)
{
    pglDMABuffer((PglPacket *)EE_UNCACHED(g_movieDisplayList), DISPLAY_LIST_SIZE);
    pglNewFrame();
    pglSetDrawFrame(frame[0], PGL_PSMCT32, alignedWidth, alignedHeight);
    pglField(PGL_FIELD_CURRENT);
    pglClearColorPacked(color);
    pglClear(PGL_COLOR_BUFFER);
    pglEndFrame();
    pglFinish();
    pglSyncFrames(0);
    pglSetDisplayBuffer(frame[0], PGL_PSMCT32, alignedWidth, alignedHeight);
    pglExecute(0);
}

/* Prepare field presentation and activate movie VSync handling. */
void displayMpegPath3::start(int field)
{
    while (pglSyncFrames(0) == field)
        ;
    pglDMABuffer((PglPacket *)EE_UNCACHED(g_movieDisplayList), DISPLAY_LIST_SIZE);
    pglNewFrame();
    pglField(field ? PGL_FIELD_EVEN : PGL_FIELD_ODD);
    pglClear(PGL_COLOR_BUFFER);
    pglEndFrame();
    pglFinish();
    pglSyncFrames(0);
    pglSetDisplayBuffer(frame[0], PGL_PSMCT32, width, height);
    pglExecute(0);
    pending = 0;
    missed = 0;
    active = 1;
    pglSetDisplayRect(0, 0, 640, 448);
}

/* Deactivate movie field presentation and clear its missed count. */
void displayMpegPath3::stop()
{
    missed = 0;
    active = 0;
}
