/* Applies a multi-sample feedback blur to the current menu surface. */
#pragma implementation "blur_2d.h"

#include "blur_2d.h"
#include "pgl.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

static const float kBlurOffsets[8][2] = {
    { -0.875f, 0.875f }, { -0.625f, -0.375f }, { -0.375f, 0.375f }, { -0.125f, -0.875f },
    { 0.125f, -0.125f }, { 0.375f, 0.625f }, { 0.625f, -0.625f }, { 0.875f, 0.125f }
};

void Blur2D::draw()
{
    BackgroundSurface *screen = g_menuRenderState.current;
    BackgroundSurface blurred(*screen);
    blurred.setFormat(PGL_PSMCT32);
    blurred.allocate();
    blurred.bindDrawFrame();
    screen->bindTexture();
    pglClearColorPacked(0);
    pglClear(PGL_COLOR_BUFFER);
    pglDisable(PGL_DEPTH_TEST);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ADD_FIXED, 0.125f);
    pglColorPacked(0xffffffff);
    pglTexParameter(PGL_TEXTURE_MIN_FILTER, PGL_NEAREST);
    pglTexParameter(PGL_TEXTURE_MAG_FILTER, PGL_NEAREST);
    pglTexParameter(PGL_TEXTURE_WRAP_S, PGL_REGION_CLAMP);
    pglTexParameter(PGL_TEXTURE_WRAP_T, PGL_REGION_CLAMP);
    pglTexRegion(0, 0, screen->width);
    pglTexRegion(1, 0, screen->height);
    pglField(PGL_FIELD_NONE);

    for (int i = 0; i < 8; ++i) {
        float offsetX = kBlurOffsets[i][0] * width;
        float offsetY = kBlurOffsets[i][1] * height;
        pglTexRectf(offsetX, offsetY, offsetX + blurred.width, offsetY + blurred.height, 0, 0,
                    screen->width, screen->height - 0.5f);
    }

    blurred.bindTexture();
    screen->bindDrawFrame();
    pglDisable(PGL_BLEND);
    pglField(PGL_FIELD_CURRENT);
    pglTexRectf(0, 0, screen->width, screen->height * 2.0f,
                0, 0, blurred.width, blurred.height);
    blurred.release();
}
