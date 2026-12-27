/* Single-course 64-byte-aligned arena and Seattle scene/track/enemy-line loader. */
#include "c_library.h"
#include "mesh.h"
#include "race_course.h"
#include "volume.h"

enum {
    COURSE_SCENE_SIZE = 0x700000,
    COURSE_DATA_SIZE = 0x80000,
    ENEMY_LINES_SIZE = 0x8000,
    COURSE_SIZE = COURSE_SCENE_SIZE + COURSE_DATA_SIZE + ENEMY_LINES_SIZE,
    COURSE_ARENA_SIZE = COURSE_SIZE + 128
};

static RaceCourse *g_firstRaceCourse = 0;

/* The memory of one course. */
void initializeCourseArena()
{
    char *memory = (char *)malloc(COURSE_ARENA_SIZE);
    g_courseArena.setMemory(memory, COURSE_ARENA_SIZE, COURSE_SIZE);
}

void shutdownCourseArena()
{
    for (RaceCourse *course = g_firstRaceCourse; course; course = course->next)
        course->unload();
    free(g_courseArena.releaseMemory());
}

RaceCourse::RaceCourse()
{
    previous = 0;
    next = g_firstRaceCourse;
    g_firstRaceCourse = this;
    if (next)
        next->previous = this;
    scene = 0;
}

RaceCourse::~RaceCourse()
{
    unload();
    RaceCourse *previous = this->previous;
    RaceCourse *next = this->next;
    if (!previous)
        g_firstRaceCourse = next;
    else
        previous->next = next;
    if (next)
        next->previous = previous;
}

void RaceCourse::update()
{
    texturePool.update();
}

void RaceCourse::unload()
{
    if (scene)
        g_courseArena.free(scene);
    scene = 0;
}

void RaceCourse::load()
{
    if (!scene) {
        scene = (CourseScene *)g_courseArena.allocate(COURSE_SIZE);
        loadVolumeFile("seattle", scene, COURSE_SCENE_SIZE);
        relocateCourseScene(scene);
        course = (CourseData *)((char *)scene + COURSE_SCENE_SIZE);
        loadVolumeFile("oldcourse/seattle.crs", course, COURSE_DATA_SIZE);
        relocateCourse(course);
        enemyLines = (EnemyLines *)((char *)course + COURSE_DATA_SIZE);
        loadVolumeFile("oldcourse/seattle.ene", enemyLines, ENEMY_LINES_SIZE);
    }
}

float RaceCourse::getStartHeading()
{
    return course->startHeading;
}

CourseVector RaceCourse::getStartPosition(int index)
{
    return course->startPositions[index];
}

int RaceCourse::resolveSection(int index, float x, float y, float z)
{
    return resolveCourseSection(course, index, x, y, z);
}

int RaceCourse::findSection(float x, float y, float z)
{
    return findNearestCourseSection(course, x, y, z);
}

float RaceCourse::getLength()
{
    return course->length;
}

float RaceCourse::getDistance(const CoursePosition *position)
{
    return interpolateCourseDistance(course, position);
}

void RaceCourse::querySurface(CourseHeightQuery *query)
{
    queryCourseSurface(course, query);
}

void RaceCourse::traceWalls(CourseWallQuery *query)
{
    traceCourseWalls(course, query);
}

int RaceCourse::findCameraShot(int lap, float distance)
{
    return findCourseCameraShot(course, lap, distance);
}

CourseCamera *RaceCourse::applyCameraShot(int index, const RaceVehicle *vehicle)
{
    applyCourseCameraShot(course, &camera, index, vehicle);
    return &camera;
}

UnitArena<64> g_courseArena;
