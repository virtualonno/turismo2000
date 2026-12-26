#include "app_display.h"
#include "c_library.h"
#include "car_state.h"
#include "game_font.h"
#include "literals.h"
#include "pglu.h"
#include "race_hud.h"

extern const char g_hudIntegerFormat[]; /* "%d" */
extern const char g_hudSpeedUnitText[]; /* "km/h" */

extern const char g_hudTimeLimitText[];
extern const char g_hudGameOverText[];
extern const char g_hudSecondsText[]; /* "sec." */

void drawTachometerFace()
{
    pglAlphaFunc(PGL_GREATER, 0.0f);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    int address = g_appDisplay.transientTextures.swap();
    pglPath(PGL_GIF_PATH);
    pglWritePixels(address, PGL_PSMCT32, 128, 0, 0, 128, 128,
                   (const unsigned char *)g_tachometerFace);
    pglPath(PGL_VIF_PATH);
    g_appDisplay.transientTextures.synchronizePaths();
    pglTexFunction(PGL_MODULATE);
    pglTexParameter(PGL_TEXTURE_HAS_ALPHA, 1);
    pglTexParameter(PGL_TEXTURE_MIN_FILTER, PGL_LINEAR);
    pglTexParameter(PGL_TEXTURE_MAG_FILTER, PGL_LINEAR);
    pglTexImage(0, address, PGL_PSMCT32, 128);
    pglTexSize(128, 128);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_ANTIALIASING);
    pglEnable(PGL_TEXTURE);
    pglShadeModel(PGL_SMOOTH);
    pglDisable(PGL_FOG);
    pglEnable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglMatrixMode(PGL_MODELVIEW);
    pgluLoadIdentity();
    pglTriangleStrip(g_tachometerVertices, 0, g_tachometerColors, g_tachometerUv, 4);
}

void drawTachometerNeedle(int rpm, int maximumRpm)
{
    float angle = rpm * -214.0f / maximumRpm + 72.0f;
    pglMatrixMode(PGL_MODELVIEW);
    pgluLoadIdentity();
    pgluRotateZ(angle);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_TEXTURE);
    pglDisable(PGL_BLEND);
    pglEnable(PGL_ANTIALIASING);
    pglTriangleStrip(g_needleTipVertices, 0, g_needleTipColors, 0, 4);
    pglTriangleStrip(g_needleTailVertices, 0, g_needleTailColors, 0, 4);
}

void drawSpeed(int speed)
{
    char text[64];
    int i;
    for (i = -63; i <= 0; ++i)
        text[-i] = 0;

    g_gameFont.select(4);
    pglColor4f(g_litSpeedRed, g_litSpeedGreen, g_litSpeedBlue, g_litSpeedRed);
    int x = 124;
    sprintf(text, g_hudIntegerFormat, speed);
    for (i = strlen(text) - 1; i >= 0; --i) {
        text[i + 1] = 0;
        pgluTextPosition(x, 136);
        pgluPrintf(text + i);
        x -= 18;
    }
    g_gameFont.select(2);
    pgluTextPosition(96, 158);
    pgluPrintf(g_hudSpeedUnitText);
}

void drawGear(int gear, int bright)
{
    char text[64];
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    const float *gearColor = &g_litGearRed;
    float r = gearColor[0], g = gearColor[1];
    pglMatrixMode(PGL_MODELVIEW);
    float b = g_litGearBlue;
    pgluLoadIdentity();
    pglDisable(PGL_TEXTURE);
    pglDisable(PGL_ANTIALIASING);
    pglEnable(PGL_BLEND);
    pglTriangleStrip(g_gearPanelVertices, 0, g_gearPanelColors, 0, 4);
    if (gear <= 0)
        text[0] = 'R';
    else
        sprintf(text, g_hudIntegerFormat, gear);
    text[1] = 0;
    if (!bright) {
        r = g_litDimGearRed;
        g = g_litDimGearGreen;
        b = g_litDimGearBlue;
    }
    g_gameFont.select(4);
    pglColor4f(r, g, b, g_litGearAlpha);
    pgluTextPosition(122, 94);
    pgluPrintf(text);
}

void drawTimeLimit(int seconds)
{
    char text[64];
    text[4] = text[3] = text[2] = text[1] = text[0] = 0;
    sprintf(text, g_hudIntegerFormat, seconds);
    pglViewport(48, 180, 200, 40);
    g_gameFont.select(2);
    pglColor4f(0.8f, 0.8f, 0.7f, 0.9f);
    pgluTextPosition(0, 30);
    pgluPrintf(g_hudTimeLimitText);
    g_gameFont.select(3);
    pglColor4f(0.8f, 0.8f, 0.7f, 0.9f);
    if (seconds < 10)
        pglColor4f(0.8f, 0.2f, 0.1f, 0.9f);
    pgluTextPosition(0, 60);
    pgluPrintf(text);
    g_gameFont.select(2);
    pgluPrintf(g_hudSecondsText);
    if (!seconds) {
        g_gameFont.select(4);
        pglViewport(0, 0, 640, 224);
        pgluTextPosition(234, 224);
        pgluPrintf(g_hudGameOverText);
    }
}

void drawRacePosition(int position)
{
    int index = position - 1;
    if (index < 0)
        index = 0;
    if (index >= POSITION_COUNT)
        index = POSITION_COUNT - 1;
    int address = g_appDisplay.transientTextures.swap();
    pglPath(PGL_GIF_PATH);
    pglWritePixels(address, PGL_PSMCT32, POSITION_WIDTH, 0, 0, POSITION_WIDTH, POSITION_WIDTH,
                   (const unsigned char *)g_positionPixels[index * POSITION_ROWS]);
    pglPath(PGL_VIF_PATH);
    g_appDisplay.transientTextures.synchronizePaths();
    pglAlphaFunc(PGL_GREATER, 0.0f);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pglTexFunction(PGL_MODULATE);
    pglTexParameter(PGL_TEXTURE_HAS_ALPHA, 1);
    pglTexParameter(PGL_TEXTURE_MIN_FILTER, PGL_LINEAR);
    pglTexParameter(PGL_TEXTURE_MAG_FILTER, PGL_LINEAR);
    pglTexImage(0, address, PGL_PSMCT32, 64);
    pglTexSize(64, 64);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_ANTIALIASING);
    pglEnable(PGL_TEXTURE);
    pglShadeModel(PGL_SMOOTH);
    pglDisable(PGL_FOG);
    pglEnable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglViewport(480, 24, 80, 21);
    pglMatrixMode(PGL_PROJECTION);
    pgluLoadIdentity();
    pglOrtho(-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f);
    pglMatrixMode(PGL_MODELVIEW);
    pgluLoadIdentity();
    pglDisable(PGL_TEXTURE);
    pglTriangleStrip(g_positionVertices, 0, g_positionShadowColors, 0, 4);
    pglEnable(PGL_TEXTURE);
    pglTriangleStrip(g_positionVertices, 0, g_positionColors, g_positionUv, 4);
}

/* FRAMES is the time that is left. */
extern "C" void drawRaceHud(const RaceVehicle *vehicle, int frames)
{
    pglDisable(PGL_LIGHTING);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglDisable(PGL_CULL_FACE);
    pglDisable(PGL_UNUSED_16);
    pglDisable(PGL_COLOR_MATERIAL);
    pglDisable(PGL_NORMALIZE);
    pgluResetTextureState();
    pglViewport(440, 130, 160, 80);
    pglMatrixMode(PGL_PROJECTION);
    pgluLoadIdentity();
    pglOrtho(-64.0f, 64.0f, -64.0f, 64.0f, -1.0f, 1.0f);
    drawTachometerFace();
    drawTachometerNeedle(vehicle->state.rpm, 8000);
    drawSpeed((int)(vehicle->state.displayedSpeed / 100.0f));
    drawGear(vehicle->state.gear, vehicle->state.driveState == DRIVE_ENGAGED);
    drawRacePosition(vehicle->state.racePosition);
    drawTimeLimit(frames / FRAME_RATE);
    pglBlendFunc(PGL_BLEND_ALPHA, 0.5f);
    pglDisable(PGL_BLEND);
}
