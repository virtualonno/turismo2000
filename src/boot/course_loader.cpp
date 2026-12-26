#include "c_library.h"
#include "course.h"
#include "mesh.h"
#include "type_info.h"
#include "unit_arena.h"
#include "volume.h"
#define __EMBEDDED_CXX__
#include <new>

enum {
    COURSE_SCENE_SIZE = 0x700000,
    COURSE_DATA_SIZE = 0x80000,
    ENEMY_LINES_SIZE = 0x8000,
    COURSE_SIZE = COURSE_SCENE_SIZE + COURSE_DATA_SIZE + ENEMY_LINES_SIZE,
    COURSE_ARENA_SIZE = COURSE_SIZE + 128
};

extern RaceCourse *g_firstRaceCourse;
extern UnitArena<64> g_courseArena;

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
    prev = 0;
    next = g_firstRaceCourse;
    g_firstRaceCourse = this;
    if (next)
        next->prev = this;
    scene = 0;
}

RaceCourse::~RaceCourse()
{
    unload();
    RaceCourse *prev = this->prev;
    RaceCourse *next = this->next;
    if (!prev)
        g_firstRaceCourse = next;
    else
        prev->next = next;
    if (next)
        next->prev = prev;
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

extern const char g_courseSceneFileName[];

void RaceCourse::load()
{
    if (!scene) {
        scene = (CourseScene *)g_courseArena.allocate(COURSE_SIZE);
        loadVolumeFile(g_courseSceneFileName, scene, COURSE_SCENE_SIZE);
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

/* The C++ start-up code calls these for g_courseArena. */
extern "C" void destroyCourseArena()
{
    typedef UnitArena<64> CourseUnitArena;
    g_courseArena.CourseUnitArena::~CourseUnitArena();
}

extern "C" void constructCourseArena()
{
    new (&g_courseArena) UnitArena<64>;
}

void UnitArena<64>::buildFreeList()
{
    unsigned int unit = ((int)memory + 63) & ~63;
    unsigned int stride = (unitSize + 63) & ~63;
    unsigned int end = (int)memory + size;
    FreeUnit *head = 0;
    usedCount = 0;
    freeCount = 0;
    for (unsigned int next = unit + stride; next <= end; next += stride) {
        ((FreeUnit *)unit)->next = head;
        head = (FreeUnit *)unit;
        unit = next;
        ++freeCount;
    }
    freeHead = head;
}

/* The copy of the inline destructor for the virtual table. */
extern "C" void destroyUnitArenaBase(_UnitArenaBase *, int) __asm__("_$_14_UnitArenaBase");
extern const struct VtableEntry g_unitArena64Vtable[] __asm__("_vt$t9UnitArena1Ui64");

extern "C" void destroyCourseUnitArena(UnitArena<64> *arena, int flags)
    __asm__("_$_t9UnitArena1Ui64");
extern "C" void destroyCourseUnitArena(UnitArena<64> *arena, int flags)
{
    arena->setVtable(g_unitArena64Vtable);
    destroyUnitArenaBase(arena, flags);
}

extern const char g_unitArena64TypeName[];
extern "C" int *getUnitArena64TypeInfo()
{
    if (!__tit9UnitArena1Ui64[0]) {
        getUnitArenaBaseTypeInfo();
        __rtti_si(__tit9UnitArena1Ui64, g_unitArena64TypeName, (const std::type_info *)__ti14_UnitArenaBase);
    }
    return __tit9UnitArena1Ui64;
}
