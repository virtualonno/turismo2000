/* Renders the course sky, distant background, and primary mesh through PGL. */
#include "ee_scalar.h"
#include "pglu.h"
#include "mesh.h"

/* Renders the sky, a 1/100-scale background pass, and the primary course mesh. */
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
    pgluScale(0.01f, 0.01f, 0.01f);
    pgluMultMatrix(matrix);
    drawCourseBackground(scene);
    pglPopMatrix();

    pglClear(PGL_DEPTH_BUFFER);
    drawCourseMesh(scene);
}

/* Enables the detail/reflection mesh pass while drawing the optional course mesh. */
extern "C" void drawCourseMesh(CourseScene *scene)
{
    enableMeshSecondPass(1);
    if (scene->course)
        drawMesh(scene->course);
    enableMeshSecondPass(0);
}

/* Draws the optional sky mesh under a temporary +15-degree Y rotation. */
extern "C" void drawCourseSky(CourseScene *scene)
{
    if (scene->sky) {
        pglPushMatrix();
        pgluRotateY(15.0f);
        drawMesh(scene->sky);
        pglPopMatrix();
    }
}

/* Draws the optional course background mesh. */
extern "C" void drawCourseBackground(CourseScene *scene)
{
    if (scene->background)
        drawMesh(scene->background);
}

/* Draws the optional course environment mesh. */
extern "C" void drawCourseEnvironment(CourseScene *scene)
{
    if (scene->environment)
        drawMesh(scene->environment);
}

/* Draws the optional extra course mesh. */
extern "C" void drawCourseExtraMesh(CourseScene *scene)
{
    if (scene->extra)
        drawMesh(scene->extra);
}

/* Relocation helpers for optional meshes and texture files in a scene archive. */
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

/* Rebases the scene, its optional mesh/texture files, and its reflection image. */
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
