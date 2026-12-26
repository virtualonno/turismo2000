#include "ee_scalar.h"
#include "literals.h"
#include "pglu.h"
#include "mesh.h"

extern "C" void drawCourseScene(CourseScene *scene)
{
    float matrix[16] __attribute__((aligned(16)));

    pglClearColorPacked(0);
    pglClear(PGL_COLOR_BUFFER | PGL_DEPTH_BUFFER);
    pglPushMatrix();
    pgluResetTranslation();
    drawCourseSky(scene);
    pglPopMatrix();

    pglClear(PGL_DEPTH_BUFFER);
    pglPushMatrix();
    pgluStoreMatrix(matrix);
    pgluLoadIdentity();
    pgluScale(g_litBackgroundScale, g_litBackgroundScale, g_litBackgroundScale);
    pgluMultMatrix(matrix);
    drawCourseBackground(scene);
    pglPopMatrix();

    pglClear(PGL_DEPTH_BUFFER);
    drawCourseMesh(scene);
}

extern "C" void drawCourseMesh(CourseScene *scene)
{
    enableMeshSecondPass(1);
    if (scene->course)
        drawMesh(scene->course);
    enableMeshSecondPass(0);
}

extern "C" void drawCourseSky(CourseScene *scene)
{
    if (scene->sky) {
        pglPushMatrix();
        pgluRotateY(15.0f);
        drawMesh(scene->sky);
        pglPopMatrix();
    }
}

extern "C" void drawCourseBackground(CourseScene *scene)
{
    if (scene->background)
        drawMesh(scene->background);
}

extern "C" void drawCourseEnvironment(CourseScene *scene)
{
    if (scene->environment)
        drawMesh(scene->environment);
}

extern "C" void drawCourseExtraMesh(CourseScene *scene)
{
    if (scene->extra)
        drawMesh(scene->extra);
}

/* The parts of a scene file, each of which may be missing. */
#define RELOCATE_MESH(mesh, distance) do { \
    if (mesh) { \
        RELOCATE(mesh, distance); \
        relocateMesh(mesh); \
    } \
} while (0)

#define RELOCATE_TEXTURES(file, distance) do { \
    if (file) { \
        RELOCATE(file, distance); \
        pgluMapTexFile(file); \
    } \
} while (0)

extern "C" void relocateCourseScene(CourseScene *scene)
{
    int delta = (char *)scene - scene->base;

    scene->base = (char *)scene;
    RELOCATE_MESH(scene->course, delta);
    RELOCATE_TEXTURES(scene->courseTextures, delta);
    RELOCATE_MESH(scene->sky, delta);
    RELOCATE_TEXTURES(scene->skyTextures, delta);
    RELOCATE_MESH(scene->background, delta);
    RELOCATE_TEXTURES(scene->backgroundTextures, delta);
    RELOCATE_MESH(scene->environment, delta);
    RELOCATE_TEXTURES(scene->environmentTextures, delta);
    RELOCATE_MESH(scene->extra, delta);
    scene->reflectionImage = (unsigned short *)((char *)scene->reflectionImage + delta);
}
