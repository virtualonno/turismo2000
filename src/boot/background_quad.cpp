#include "mesh.h"
#include "pglu.h"

void beginEnvironmentMapDraw()
{
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_ALPHA_TEST);
    pglMatrixMode(PGL_PROJECTION);
    pgluLoadIdentity();
    pglOrtho(-1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f);
    pglMatrixMode(PGL_MODELVIEW);
    pgluLoadIdentity();
}

void endEnvironmentMapDraw()
{
    pglEnable(PGL_DEPTH_TEST);
}

extern float g_environmentMapCenterVertices[][3];
extern float g_environmentMapCenterUV[][2];

extern "C" void drawEnvironmentMapCenter()
{
    beginEnvironmentMapDraw();
    pglEnable(PGL_TRIANGLE_FAN);
    pglTriangleStrip(g_environmentMapCenterVertices[0], 0, 0, g_environmentMapCenterUV[0], 26);
    pglDisable(PGL_TRIANGLE_FAN);
    endEnvironmentMapDraw();
}

extern float g_environmentMapSideVertices0[][3], g_environmentMapSideUV0[][2];
extern float g_environmentMapSideVertices1[][3], g_environmentMapSideUV1[][2];
extern float g_environmentMapSideVertices2[][3], g_environmentMapSideUV2[][2];
extern float g_environmentMapSideVertices3[][3], g_environmentMapSideUV3[][2];
extern float g_environmentMapSideVertices4[][3], g_environmentMapSideUV4[][2];
extern float g_environmentMapSideVertices5[][3], g_environmentMapSideUV5[][2];
extern float g_environmentMapSideVertices6[][3], g_environmentMapSideUV6[][2];
extern float g_environmentMapSideVertices7[][3], g_environmentMapSideUV7[][2];

extern "C" void drawEnvironmentMapSide(float angle)
{
    beginEnvironmentMapDraw();
    pgluRotateZ(angle);
    pglTriangleStrip(g_environmentMapSideVertices0[0], 0, 0, g_environmentMapSideUV0[0], 18);
    pglTriangleStrip(g_environmentMapSideVertices1[0], 0, 0, g_environmentMapSideUV1[0], 18);
    pglTriangleStrip(g_environmentMapSideVertices2[0], 0, 0, g_environmentMapSideUV2[0], 18);
    pglTriangleStrip(g_environmentMapSideVertices3[0], 0, 0, g_environmentMapSideUV3[0], 18);
    pglTriangleStrip(g_environmentMapSideVertices4[0], 0, 0, g_environmentMapSideUV4[0], 18);
    pglTriangleStrip(g_environmentMapSideVertices5[0], 0, 0, g_environmentMapSideUV5[0], 18);
    pglTriangleStrip(g_environmentMapSideVertices6[0], 0, 0, g_environmentMapSideUV6[0], 18);
    pglTriangleStrip(g_environmentMapSideVertices7[0], 0, 0, g_environmentMapSideUV7[0], 18);
    endEnvironmentMapDraw();
}
