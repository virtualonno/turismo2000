#ifndef COURSE_H
#define COURSE_H

#include "camera.h"
#include "texture_pool.h"

struct CourseScene;
struct EnemyLines;
struct RaceVehicle;

/* The course file (.crs). Coordinates are in metres and y points up. */

enum { COURSE_SURFACE_NONE = 0x7fffffff };

struct CourseVertex {
    float x, y, z;
    unsigned char attribute;        /* the surface at the first corner of a triangle, its
                                       material at the second */
    unsigned char unused13[3];
};

struct CourseTriangle {
    CourseVertex vertices[3];

    const CourseVertex &vertex(int index) const { return vertices[index]; }
};

struct CourseSurface {
    int count;
    int unused4[3];
    CourseTriangle triangles[1];
};

/* A wall runs from (x0, z0) to (x1, z1) and stops what crosses it from its left to its right,
   seen from above. */
struct CourseWall {
    float x0, z0, x1, z1;
};

struct CourseWallList {
    int count;
    int unused4[3];
    CourseWall walls[1];
};

/* The course from one cross plane to the next one. */
struct CourseSection {
    float x, y, z, unused12;        /* a point of the plane */
    float normalX, normalY, normalZ, unused28;
    float distance;                 /* from the start line */
    float inScale, outScale;        /* weights of the planes in between */
    short prev, next;
    CourseWallList *walls;
    CourseSurface *surface;
    int unused56[2];
};

enum { CAMERA_PATH_LINEAR, CAMERA_PATH_CURVED };

struct CameraPathPoint {
    float length;                   /* to this point, or of the curve from here */
    float position[3];
};

/* The third-degree curve of each coordinate, from the cubic term down. */
struct CameraPathCurve {
    CameraPathPoint start;
    float scale;
    float x[3], y[3], z[3];
};

struct CameraPath {
    unsigned short kind, count;
    union {
        CameraPathPoint points[1];
        CameraPathCurve curves[1];
    };
};

enum CameraShotFlags {
    CAMERA_SHOT_PATH = 0,           /* the zoom changes evenly */
    CAMERA_SHOT_FIXED = 1,
    CAMERA_SHOT_MOUNT = 2,          /* fixed to the car */
    CAMERA_SHOT_TRACKING = 3,       /* a path, with a zoom that follows the distance */
    CAMERA_SHOT_KIND_MASK = 15,
    CAMERA_SHOT_PARTICLES = 0x2000  /* draws the particle field */
};

/* Shows the car between two distances from the start line, which can span the line. */
struct CameraShot {
    unsigned short flags, firstLap, lastLap;
    unsigned short unused6;
    float start, end;
    union {
        struct Path {
            float startZoom, endZoom;
            float unused8[2];
            CameraPath path;
        } path;
        struct Fixed {
            float zoom;
            float x, y, z;
            float pitch, yaw, roll;     /* degrees */
        } fixed;
        struct Mount {
            unsigned int index;     /* into g_mountCameras */
            float zoom;
        } mount;
        struct Tracking {
            float maximumZoom, minimumZoom;
            float unused8[3];
            CameraPath path;
        } tracking;
    };
};

struct CameraShotList {
    unsigned short count;
    unsigned short period;          /* laps after which the shots repeat, or 0 */
    CameraShot *shots[1];
};

/* x, y, z and an unused float, in one register. */
typedef unsigned int CourseVector __attribute__((mode(TI)));

struct CourseData {
    int unused0[2];
    CameraShotList *cameraShots;
    int unused12[20];
    float startHeading;             /* in radians */
    CourseVector startPositions[18];
    float length;
    unsigned int sectionCount;
    int unused392[14];
    CourseSection sections[1];
};

/* Coordinates of queries are 16.16 fixed point. */

class CoursePosition {
public:
    int x, y, z;
    int section;

    void set(int newX, int newY, int newZ) { x = newX; y = newY; z = newZ; }
    /* From the coordinates of a car: 12 fraction bits, x and y on the ground. */
    void setFromCar(int carX, int carY, int carZ) {
        x = carX << 4;
        y = carZ << 4;
        z = -(carY << 4);
    }
    void setSection(int newSection) { section = newSection; }
    int getSection() const { return section; }
};

struct CourseHeightQuery {
    int x, y, z;
    int section;                    /* of the surface that was found */
    int height;                     /* COURSE_SURFACE_NONE if there is none */
    unsigned char surface, material;
    unsigned char pit;              /* always 0; the lines for the pit ask for it */
};

struct CourseWallQuery {
    int start[3], end[3];
    int unused24;
    int fraction;                   /* 4096 if the way is free, or else the cosine between the way
                                       and the wall, wherever on the way they meet */
    int directionX, directionY;     /* along the wall, in the coordinates of the cars */
};

extern "C" {
char *getCameraPathEnd(CameraPath *path);
char *getCameraShotEnd(CameraShot *shot);
char *relocateCameraShots(CameraShotList *list);
char *getWallListEnd(CourseWallList *list);
char *getSurfaceListEnd(CourseSurface *surface);
CourseData *relocateCourse(CourseData *course);

int resolveCourseSection(CourseData *course, int index, float x, float y, float z);
int findNearestCourseSection(CourseData *course, float x, float y, float z);
float interpolateCourseDistance(CourseData *course, const CoursePosition *position);
void queryCourseSurface(CourseData *course, CourseHeightQuery *query);
int querySectionSurface(CourseData *course, CourseHeightQuery *query, CourseSurface *surface);
void traceCourseWalls(CourseData *course, CourseWallQuery *query);
void traceSectionWalls(CourseData *course, CourseWallQuery *query, CourseWallList *list);

int findCourseCameraShot(CourseData *course, int lap, float distance);
void applyCourseCameraShot(CourseData *course, CourseCamera *camera, int index,
                           const RaceVehicle *vehicle);

/* DISTANCE is a fraction of the path. */
void sampleLinearPath(float *position, const CameraPath *path, float distance);
void sampleCurvedPath(float *position, const CameraPath *path, float distance);
void sampleCameraPath(float *position, const CameraPath *path, float distance);
void applyLookDirection(float x, float y, float z);
}

float getLinearPathLength(const CameraPath *path);
float getCurvedPathLength(const CameraPath *path);

/* The course of a race with its scene, the lines of the other cars and its effects. */
class RaceCourse {
public:
    RaceCourse();
    ~RaceCourse();
    static void *operator new(__SIZE_TYPE__ size);
    static void operator delete(void *course);
    void update();
    void unload();
    void load();
    float getStartHeading();
    CourseVector getStartPosition(int index);
    int resolveSection(int index, float x, float y, float z);
    int findSection(float x, float y, float z);
    float getLength();
    float getDistance(const CoursePosition *position);
    void querySurface(CourseHeightQuery *query);
    void traceWalls(CourseWallQuery *query);
    int findCameraShot(int lap, float distance);
    CourseCamera *applyCameraShot(int index, const RaceVehicle *vehicle);

    RaceCourse *prev, *next;        /* of all the courses there are */
    CourseScene *scene;             /* start of the memory unit with the three files */
    CourseData *course;
    EnemyLines *enemyLines;
    UTexPool texturePool;
    CourseCamera camera;
};

extern "C" {
void initializeCourseArena();
void shutdownCourseArena();
}

#endif
