#ifndef MESH_H
#define MESH_H

#include "pglu_texture.h"

struct TexFile;
struct PgluTstripList;

/* Corners are packed, so the three coordinates are read as a long and an int. */
struct MeshCorner {
    long xy __attribute__((packed));
    int z;
};

/* The strip lists of a part, by the pass that draws them. */
enum MeshPass {
    MESH_REFLECTION_LIGHT,      /* added to the reflection when the second pass is on */
    MESH_SOLID,                 /* alpha tested */
    MESH_BLENDED,
    MESH_REFLECTION,            /* textured with the reflection image */
    MESH_OVERLAY,               /* blended over everything else */
    MESH_SOLID_DETAIL,          /* follows the solid strips when the second pass is on */
    MESH_PASS_COUNT
};

/* A part is culled by its bounding box. */
struct MeshPart {
    unsigned short flags, bank;
    char *base;
    PgluTstripList *lists[MESH_PASS_COUNT];
    MeshCorner corners[8];
};

struct Mesh {
    int flags;
    unsigned char *base;        /* address the stored pointers are relative to */
    unsigned short partCount, materialCount;
    MeshPart *parts;
    PgluMaterial *materials;
};

/* The scene file of a course. Every mesh is followed by its textures. */
struct CourseScene {
    char *base;
    Mesh *course;
    TexFile *courseTextures;
    Mesh *sky;
    TexFile *skyTextures;
    Mesh *background;
    TexFile *backgroundTextures;
    Mesh *environment;          /* simplified course for the environment map */
    TexFile *environmentTextures;
    Mesh *extra;
    unsigned short *reflectionImage; /* 256x256 in 16 bits, blended over the environment map */
};

struct BackgroundSurface;
class CameraBase;

extern "C" {
void enableMeshReflection(unsigned int enabled);
void enableMeshDepthBias(unsigned int enabled);
void rejectClippedMeshParts(int enabled);
void enableMeshSecondPass(unsigned int enabled);
void relocateMeshPart(MeshPart *part, int offset);
void relocateMesh(Mesh *mesh);
void drawMeshPart(Mesh *mesh, int index);
void drawMesh(Mesh *mesh);
float getMeshPartWidth(Mesh *mesh, int index);

void drawCourseScene(CourseScene *scene);
void drawCourseMesh(CourseScene *scene);
void drawCourseSky(CourseScene *scene);
void drawCourseBackground(CourseScene *scene);
void drawCourseEnvironment(CourseScene *scene);
void drawCourseExtraMesh(CourseScene *scene);
void relocateCourseScene(CourseScene *scene);

/* course_background.cpp */
void drawEnvironmentScene(CourseScene *scene, CameraBase *camera);
void renderEnvironmentMap(BackgroundSurface *map, CourseScene *scene, CameraBase *camera);

/* background_quad.cpp */
void drawEnvironmentMapCenter(void);
void drawEnvironmentMapSide(float angle);
}

#endif
