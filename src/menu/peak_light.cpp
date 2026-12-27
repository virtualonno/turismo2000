/* Builds the menu peak-light effect from a sampled screen patch and a glow disc. */
#pragma implementation "peak_light.h"

#include "peak_light.h"
#include "pgl.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

void PeakLight::draw()
{
    BackgroundSurface sample;
    sample.setSize(8, 8);
    sample.setFormat(PGL_PSMCT32);
    sample.setView(0, 0, 8, 8);
    sample.allocate();

    /* Reduce the part of the screen behind the light to one pixel. */
    BackgroundSurface *screen = g_menuRenderState.current;
    float scaleX = screen->width / MENU_WIDTH;
    float scaleY = screen->height / MENU_HEIGHT;
    float screenX = (x - MENU_LEFT) * scaleX;
    float screenY = (y - MENU_TOP) * scaleY;
    screen->bindTexture();
    sample.bindDrawFrame();
    pglColorMask(1, 1, 1, 1);
    pglColorPacked(0xffffffff);
    int left = (int)(screenX - params[0]);
    int top = (int)(screenY - params[1]);
    int right = (int)(screenX + params[0]);
    int bottom = (int)(screenY + params[1]);
    pglTexRect(0, 0, 8, 8, left, top, right, bottom);
    sample.bindTexture();
    pglColorPacked(0xffffffff);
    downsampleMenuTextureInStages(1, 1, 8, 8);
    pglColorMask(1, 1, 1, 0);
    pglColorPacked(0x80808080);
    pglRect(0, 0, 8, 8);
    pglRequestTextureFlush();

    pglColorMask(1, 1, 1, 1);
    screen->bindDrawFrame();
    Drawable::draw();
    int i;
    float *weights = (float *)pglAllocatePacket(17);
    for (i = 67; i >= 0; --i)
        weights[i] = 0.125f;
    unsigned int inner = packVertexColor(0);
    unsigned int outer = packVertexColor(1);
    for (i = 0; i < (int)params[2]; ++i)
        pglDrawDisc(inner, outer, weights, x, y, 0.0f, width * 0.02f);
    sample.release();
}
