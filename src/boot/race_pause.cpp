#include "game_font.h"
#include "race_festival.h"
#include "type_info.h"

RacePause::RacePause()
{
    reset();
}

RacePause::~RacePause()
{
}

void RacePause::reset()
{
    selection = CONTINUE;
}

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

extern float g_pauseBackdropVertices[];
extern unsigned int g_pauseBackdropColors[];
extern short g_pauseLinePositions[][2];
extern const char *g_pauseLineTexts[];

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
    pglTriangleStrip(g_pauseBackdropVertices, 0, g_pauseBackdropColors, 0, 4);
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

int RacePause::getSelection()
{
    return selection;
}

extern "C" int *getRacePauseTypeInfo()
{
    if (!__ti9RacePause[0])
        __rtti_user(__ti9RacePause, "9RacePause");
    return __ti9RacePause;
}
