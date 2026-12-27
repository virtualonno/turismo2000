/* Orthographic quad/strip meshes projecting captured scene views into the reflection map. */
#include "camera.h"
#include "mesh.h"
#include "pglu.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

#include "environment_map_data.inc"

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

extern "C" void drawEnvironmentMapCenter()
{
    beginEnvironmentMapDraw();
    pglEnable(PGL_TRIANGLE_FAN);
    pglTriangleStrip(g_environmentMapCenterVertices[0], 0, 0, g_environmentMapCenterUV[0], 26);
    pglDisable(PGL_TRIANGLE_FAN);
    endEnvironmentMapDraw();
}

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
