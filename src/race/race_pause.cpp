/* Provides the race pause selection state, controller handling, and overlay renderer. */
#include "game_font.h"
#include "race_pause.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

/* Constructs the pause menu with Continue selected. */
RacePause::RacePause()
{
    reset();
}

/* The pause menu owns no resources. */
RacePause::~RacePause()
{
}

/* Restores the default Continue selection. */
void RacePause::reset()
{
    selection = CONTINUE;
}

/* Applies navigation and returns the selected action or cancellation state. */
int RacePause::update(Control *control)
{
    int buttons = control->getPressedButtons();
    if (buttons & BUTTON_UP)
        selection = CONTINUE;
    if (buttons & BUTTON_DOWN)
        selection = QUIT;
    if (buttons & (BUTTON_CIRCLE | BUTTON_CROSS))
        return selection;
    return (buttons & (BUTTON_TRIANGLE | BUTTON_SQUARE)) != 0;
}

static float g_pauseBackdropVertices[4][3] __attribute__((aligned(16))) = {
    { -1.0f, 1.0f, 0.0f },
    { 1.0f, 1.0f, 0.0f },
    { -1.0f, -1.0f, 0.0f },
    { 1.0f, -1.0f, 0.0f }
};
static unsigned int g_pauseBackdropColors[4] = { 0x50000000, 0x50000000, 0x50000000, 0x50000000 };
static short g_pauseLinePositions[4][2] = { { 0, 0 }, { 52, 28 }, { 74, 52 }, { 0, 0 } };
static const char *g_pauseLineTexts[3] = { "", "Continue", "Exit" };

/* Draws the translucent pause panel and its two selectable labels. */
void RacePause::draw(BackgroundSurface *surface, RaceContext *, RaceCameraBase *)
{
    surface->bindDrawFrame();
    pglViewport(224, 96, 192, 32);
    pglMatrixMode(PGL_PROJECTION);
    pgluLoadIdentity();
    pglOrtho(-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f);
    pglMatrixMode(PGL_MODELVIEW);
    pgluLoadIdentity();
    pglAlphaFunc(PGL_GREATER, 0.0f);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_TEXTURE);
    pglDisable(PGL_FOG);
    pglEnable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglColor4f(0.0f, 0.0f, 0.0f, 0.5f);
    pglTriangleStrip(&g_pauseBackdropVertices[0][0], 0, g_pauseBackdropColors, 0, 4);
    g_gameFont.select(2);
    for (int i = 1; i < 3; ++i) {
        pglColor4f(0.8f, 0.8f, 0.7f, 0.3f);
        if (selection == i)
            pglColor4f(0.5f, 0.7f, 0.8f, 0.9f);
        pgluTextPosition(g_pauseLinePositions[i][0], g_pauseLinePositions[i][1]);
        pgluPrintf(g_pauseLineTexts[i]);
    }
    pglBlendFunc(PGL_BLEND_ALPHA, 0.5f);
    pglDisable(PGL_BLEND);
}

/* Returns the current pause-menu selection. */
int RacePause::getSelection()
{
    return selection;
}
