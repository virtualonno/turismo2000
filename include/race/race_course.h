#ifndef RACE_COURSE_H
#define RACE_COURSE_H

#include "camera.h"
#include "course.h"
#include "texture_pool.h"
#include "unit_arena.h"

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

    RaceCourse *previous, *next;    /* of all the courses there are */
    CourseScene *scene;             /* start of the memory unit with the three files */
    CourseData *course;
    EnemyLines *enemyLines;
    UTexPool texturePool;
    CourseCamera camera;
};

extern UnitArena<64> g_courseArena;

extern "C" {
void initializeCourseArena(void);
void shutdownCourseArena(void);
}

#endif
