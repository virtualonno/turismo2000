#include "background_surface.h"
#include "camera.h"
#include "material_callback.h"
#include "mesh.h"
#include "pglu.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

/* Renders the sky dome and course environment geometry into a reflection capture target. */
extern "C" void drawEnvironmentScene(CourseScene *scene, CameraBase *camera)
{
    pglEnable(PGL_CULL_FACE);
    pglEnable(PGL_DEPTH_TEST);
    pglDepthFunc(PGL_LEQUAL);
    pglClear(PGL_COLOR_BUFFER | PGL_DEPTH_BUFFER);
    MaterialCallback environment(&scene->environmentTextures, 0, 0);
    MaterialCallback sky(&scene->skyTextures, 0, 0);
    environment.upload = 0;
    sky.upload = 0;
    pglPushMatrix();
    camera->applyView();
    pglPushMatrix();
    pgluResetTranslation();
    sky.bind();
    drawCourseSky(scene);
    pglPopMatrix();
    pglClear(PGL_DEPTH_BUFFER);
    environment.bind();
    drawCourseEnvironment(scene);
    pglPopMatrix();
    pglDisable(PGL_CULL_FACE);
}

/* Four views of 120 degrees are joined in one picture: the one straight ahead is its middle,
   and the three at right angles to that one are around it. */
extern "C" void renderEnvironmentMap(BackgroundSurface *map, CourseScene *scene,
                                     CameraBase *camera)
{
    BackgroundSurface color(PGL_PSMCT32, 256, 256);
    BackgroundSurface depth(&color, PGL_PSMZ24);

    pglClearColorPacked(0);
    pglMatrixMode(PGL_PROJECTION);
    pgluLoadIdentity();
    pglScaledFrustum(-0.866025f, 0.866025f, -0.5f, 1.0f, 0.001f,
                     20.0f, 1.0f);
    pglMatrixMode(PGL_MODELVIEW);
    pgluLoadIdentity();
    color.bindDrawFrame();
    depth.bindDepthBuffer();
    drawEnvironmentScene(scene, camera);
    pglRequestTextureFlush();
    map->bindDrawFrame();
    color.bindTexture();
    pglClear(PGL_COLOR_BUFFER);
    drawEnvironmentMapCenter();

    for (int i = 0; i < 3; i++) {
        pglMatrixMode(PGL_PROJECTION);
        pgluLoadIdentity();
        pglScaledFrustum(-0.866025f, 0.866025f, -1.0f, 1.0f, 0.001f, 20.0f, 0.5f);
        pglMatrixMode(PGL_MODELVIEW);
        pgluLoadIdentity();
        pgluRotateX(90.0f);
        float angle = i * 120.0f;
        pgluRotateZ(angle);
        color.bindDrawFrame();
        depth.bindDepthBuffer();
        drawEnvironmentScene(scene, camera);
        pglRequestTextureFlush();
        map->bindDrawFrame();
        color.bindTexture();
        drawEnvironmentMapSide(angle);
    }
    pglRequestTextureFlush();
}
