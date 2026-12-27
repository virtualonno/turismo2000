/* Course AI line (.ene) relocation, section tracing, surface sampling, and fallback lookup. */
#include "c_library.h"
#include "enemy_lines.h"
#include "race_course.h"
#include "race_simulation.h"

/* Heights for looking down on the course, 12 and 16 fraction bits. */
enum { ABOVE_CAR = 100 << 12, ABOVE_COURSE = 100 << 16 };

/* Resolves the course section containing a Q12 (x, y) course-line point. */
int resolveCourseLinePointSection(RaceCourse *course, int x, int y, int section)
{
    CoursePosition query;
    query.x = x << 4;
    query.y = ABOVE_CAR;            /* not shifted like the other two */
    query.z = -(y << 4);
    query.section = section;
    course->getDistance(&query);
    return query.section;
}

unsigned char g_courseLineInitializationOrder[LINE_KINDS] = { 6, 0, 1, 2, 5, 3, 4 };

signed char g_courseLineFallbackOrder[7][5] __attribute__((aligned(8))) = {
    { -1, -1, -1, -1, 0 },
    { 1, 6, 2, 3, 0 },
    { 2, 6, 1, 3, 0 },
    { 3, 6, 1, 2, 0 },
    { 4, -1, -1, -1, 0 },
    { -1, -1, -1, -1, 0 },
    { 6, 0, 1, 2, 3 }
};

/* Follows the way from the point before INDEX to that point in short steps, so that the
   section is never lost. Tells the curves to the left from those to the right on the way. */
extern "C" int traceCourseLineSegmentSection(RaceCourse *course, EnemyLinePoint *points,
                                             int index, int section, int line)
{
    int previous = index - 1;
    int x = points[previous].x;
    int y = points[previous].y;
    int endX = points[index].x;
    int endY = points[index].y;
    if (!points[previous].curve) {
        int steps = approximateDistance2D(x - endX, y - endY) / (20 << 12);
        if (!steps)
            steps = 1;
        for (int i = 1; i <= steps; i++) {
            int t = (i << 12) / steps;
            int px = fixedMulQ12(t, endX - x) + x;
            int py = fixedMulQ12(t, endY - y) + y;
            section = resolveCourseLinePointSection(course, px, py, section);
        }
    } else {
        int angle = points[previous].heading & 4095;
        int radius = points[previous].radius;
        int cosine = g_cosineTable[angle];
        int sine = -g_sineTable[angle];
        int cx = x - fixedMulQ12(cosine, radius);
        int cy = y + fixedMulQ12(sine, radius);
        int a = ATAN2_Q12(cx - x, y - cy);
        int b = ATAN2_Q12(cx - endX, endY - cy);
        int steps;
        if (radius > 0) {
            if (b < a)
                b += 4096;
            points[previous].curve = SEGMENT_LEFT_CURVE;
            steps = (b - a) / DEGREES(15);
            if (!steps)
                steps = 1;
        } else {
            if (a < b)
                a += 4096;
            points[previous].curve = SEGMENT_RIGHT_CURVE;
            steps = (a - b) / DEGREES(15);
            if (!steps)
                steps = 1;
            radius = -radius;
        }
        /* Where this line curves, the passing lines have changed sides. */
        if (line == LINE_EMERGENCY)
            points[previous].curve = 1;
        for (int i = 1; i <= steps; i++) {
            int t = (i << 12) / steps;
            int theta = (a + fixedMulQ12(t, b - a)) & 4095;
            int px = cx - fixedMulQ12(g_sineTable[theta], radius);
            int py = cy + fixedMulQ12(g_cosineTable[theta], radius);
            section = resolveCourseLinePointSection(course, px, py, section);
        }
    }
    return section;
}

/* Queries course surface height at Q12 (x, y, z) and updates section on hit. */
int queryCourseSurfaceHeight(RaceCourse *course, int x, int y, int z, int *section)
{
    CourseHeightQuery query;
    query.x = x << 4;
    query.y = z << 4;
    query.z = -(y << 4);
    query.section = *section;
    course->querySurface(&query);

    int height = query.height;
    if (height != COURSE_SURFACE_NONE) {
        *section = query.section;
        height >>= 4;
    }
    return height;
}

/* The surface at a point, with its slopes over one metre along and across the direction. */
extern "C" int sampleCourseLineSurface(RaceCourse *course, int *height, int *pitch, int *roll,
                                       int *surface, int *material, int *pit, int x, int y,
                                       int angle, int section)
{
    const int missing = COURSE_SURFACE_NONE;
    CourseHeightQuery query;
    int dx = fixedMulQ12(g_sineTable[angle & 4095], 2048);
    int dy = fixedMulQ12(g_cosineTable[angle & 4095], 2048);
    int block = section;
    int center;
    query.x = x << 4;
    query.y = ABOVE_COURSE;
    query.z = -(y << 4);
    query.section = section;
    course->querySurface(&query);
    if (query.height != missing) {
        center = query.height >> 4;
        *pit = query.pit;
        *surface = query.surface;
        *material = query.material;
    } else {
        center = missing;
        *pit = 0;
        *surface = 0;
        *material = 0;
    }

    int front = queryCourseSurfaceHeight(course, x - dx, y + dy, ABOVE_CAR, &block);
    int rear = queryCourseSurfaceHeight(course, x + dx, y - dy, ABOVE_CAR, &block);
    int left = queryCourseSurfaceHeight(course, x - dy, y - dx, ABOVE_CAR, &block);
    int right = queryCourseSurfaceHeight(course, x + dy, y + dx, ABOVE_CAR, &block);
    if (center == missing)
        return 0;
    if (front == missing && rear == missing)
        return 0;
    if (left == missing && right == missing)
        return 0;

    *height = center;
    /* Use a half-length baseline if only one end of an axis hit the surface. */
    if (front == missing)
        *pitch = RADIANS_TO_ANGLE(atan2f((center - rear) * (1.0f / 4096.0f), 0.5f));
    else if (rear == missing)
        *pitch = RADIANS_TO_ANGLE(atan2f((front - center) * (1.0f / 4096.0f), 0.5f));
    else
        *pitch = RADIANS_TO_ANGLE(atan2f((front - rear) * (1.0f / 4096.0f), 1.0f));
    if (left == missing)
        *roll = RADIANS_TO_ANGLE(atan2f((center - right) * (1.0f / 4096.0f), 0.5f));
    else if (right == missing)
        *roll = RADIANS_TO_ANGLE(atan2f((left - center) * (1.0f / 4096.0f), 0.5f));
    else
        *roll = RADIANS_TO_ANGLE(atan2f((left - right) * (1.0f / 4096.0f), 1.0f));
    return 1;
}

/* Looks for a point from each section that the best line goes through. */
int findSurfaceFromCourseLineSections(RaceSimulation *race, int *section, int x, int y,
                                      int *height)
{
    int kind = selectAvailableCourseLine(race, LINE_ATTACK);
    if (kind == LINE_NONE)
        return 0;

    EnemyLine *line = race->enemyLines->lines[kind];
    int count = line->pointCount;
    EnemyLinePoint *points = line->points;
    for (int i = 0; i < count; ++i) {
        int block = points[i].section;
        int z = queryCourseSurfaceHeight(race->course, x, y, ABOVE_CAR, &block);
        if (z != COURSE_SURFACE_NONE) {
            *height = z;
            *section = block;
            return 1;
        }
    }
    return 0;
}

/* Relocates loaded .ene course lines, traces control-point sections, and samples surface slopes. */
extern "C" int initializeEnemyLines(RaceSimulation *race, EnemyLines *lines)
{
    CoursePosition query;
    enum TraceLevel { Silent, Warnings, Verbose };
    TraceLevel debug = Silent;
    int k, i, relocate, count;
    int length = getCourseLengthFixed(race);
    relocate = 0;
    race->enemyLines = lines;
    if (debug == Verbose)
        printf("Initializing Enemy Line....\n");
    /* A positive version marks file offsets and unconverted coordinates. */
    if (lines->version > 0) {
        relocate = 1;
        lines->version = -lines->version;
    }

    for (k = 0; k < LINE_KINDS; ++k) {
        int type = g_courseLineInitializationOrder[k];
        EnemyLines *base = race->enemyLines;
        EnemyLine **slots = base->lines;
        int previous = 0;
        EnemyLine **slot = &slots[type];
        /* The slot holds a byte offset until the first relocation. */
        i = (int)*slot;
        /* Both pit lanes are skipped even though the point loop has pit handling. */
        if (type == LINE_PIT_IN || type == LINE_PIT_STOP)
            continue;
        if (!i)
            continue;
        if (relocate)
            *slot = (EnemyLine *)((char *)base + i);

        count = (*slot)->pointCount;
        EnemyLinePoint *points = (*slot)->points;
        if (debug == Verbose)
            printf("Initializing lane #%d/%d (nAttackInfo=%d, type=%s).\n", type + 1,
                   race->enemyLines->lineCount, count, g_courseLineNames[type]);

        int section = 0;
        for (i = 0; i < count; ++i) {
            if (debug == Verbose)
                printf("   Control Point #%d/%d:\n", i + 1, count);
            if (relocate) {
                points[i].x = -points[i].x;
                points[i].y = -points[i].y;
                points[i].heading += 2048;
            }
            int x = points[i].x << 4;
            int y = ABOVE_COURSE;
            int z = points[i].y << 4;
            if (type != LINE_PIT_STOP) {
                if (i == 0) {
                    query.set(x, y, -z);
                    query.setSection(section);
                    race->course->getDistance(&query);
                    section = query.getSection();
                } else {
                    section =
                        traceCourseLineSegmentSection(race->course, points, i, section, type);
                }
            } else {
                int height;
                findSurfaceFromCourseLineSections(race, &section, points[i].x, points[i].y,
                                                  &height);
            }
            points[i].section = section;
            query.set(x, y, -z);
            query.setSection(section);
            points[i].distance = (int)(race->course->getDistance(&query) * 65536.0f);
            points[i].z = 0;
            points[i].pitch = 0;
            points[i].roll = 0;
            points[i].surface = 0;
            points[i].material = 0;

            int height, pitch, roll, surface, material, pit;
            if (type != LINE_EMERGENCY) {
                if (sampleCourseLineSurface(race->course, &height, &pitch, &roll, &surface,
                                            &material, &pit, points[i].x, points[i].y,
                                            points[i].heading, section)) {
                    points[i].z = height;
                    points[i].pitch = pitch;
                    points[i].roll = roll;
                    points[i].surface = surface;
                    points[i].material = material;
                } else if (debug != Silent) {
                    printf("Warning: CP %d of %s is not on surface.\n", i,
                           g_courseLineNames[type]);
                }
            }
            if (type == LINE_PIT_STOP) {
                if (points[i].distance < length / 2)
                    points[i].distance += length;
                if (debug != Silent) {
                    if (i == 0 || i == count - 1) {
                        if (pit)
                            printf("Warning: both end CPs of %s must be outside pit; %d is not.\n",
                                   g_courseLineNames[LINE_PIT_STOP], i);
                    } else if (!pit) {
                        printf(
                            "Warning: CPs except both end of %s must be inside pit; %d is not.\n",
                            g_courseLineNames[LINE_PIT_STOP], i);
                    }
                }
            }
            if (debug == Verbose) {
                printf("CP#%-2d: ", i);
                printf("Block=%-3d, ", section);
                printf("(Rx,Ry,Rz)=(%-5d,%-5d,%-5d)", points[i].pitch, points[i].roll,
                       points[i].heading);
                printf("V=%-9d, ", points[i].distance);
                printf("(X,Y,Z)=(%-6d,%-6d,%-6d), ", points[i].x, points[i].y, points[i].z);
                printf("\n");
            }
            if (points[i].distance <= previous) {
                if (debug != Silent)
                    printf("Warning: CPs of %s are not in order (%d->%d):(%d->%d).\n",
                           g_courseLineNames[type], i - 1, i, previous, points[i].distance);
            }
            previous = points[i].distance;
        }
    }
    if (debug == Verbose)
        printf("Enemy line initialized.\n");
    return 1;
}

/* Places a car on the best available course line at the given meter offset and computes heading. */
extern "C" int computeCourseLinePlacement(RaceSimulation *race, int *section, int *x, int *y,
                                          int *height, int *heading, int offset)
{
    int x0, y0, x1, y1;
    int length = getCourseLengthFixed(race);
    int kind = selectAvailableCourseLine(race, LINE_ATTACK);
    if (kind == LINE_NONE)
        return 0;
    EnemyLine *line = race->enemyLines->lines[kind];
    int count = line->pointCount;
    EnemyLinePoint *points = line->points;
    int distance = offset << 16;
    int limit = length - (20 << 16);
    if (distance < -limit)
        distance = -limit;
    else if (distance > limit)
        distance = limit;
    while (distance <= -1)
        distance += length;
    while (distance >= length)
        distance -= length;
    int index = count - 1;
    int block = points[count - 1].section;
    for (int i = 0; i < count; ++i) {
        if (points[i].distance >= distance) {
            block = points[i].section;
            index = i;
            break;
        }
    }
    interpolateCourseLinePosition(race, kind, index, distance, &x0, &y0);
    interpolateCourseLinePosition(race, kind, index, distance + (10 << 16), &x1, &y1);
    *section = block;
    *x = x0;
    *y = y0;
    *height = ABOVE_CAR;
    *heading = ATAN2_Q12(x0 - x1, y1 - y0);
    return offset;
}

/* Counts the cars from behind if the course has a pit. */
int getInitialCarReverseIndex(RaceSimulation *race, int index)
{
    if (!race->enemyLines->lines[LINE_PIT_STOP])
        return 0;
    return 8 - index;
}

/* Selects the first populated course line matching the fallback order, or LINE_NONE. */
int selectAvailableCourseLine(const RaceSimulation *race, unsigned int line)
{
    if (line >= LINE_KINDS)
        line = LINE_ATTACK;
    const EnemyLines *lines = race->enemyLines;
    if (!lines)
        return LINE_NONE;

    const signed char *order = g_courseLineFallbackOrder[line];
    /* The order ends with LINE_NONE, for which lineCount stands before the lines. */
    for (int i = 0; i < 5; i++, order++) {
        int kind = *order;
        if (lines->lines[kind])
            return kind;
    }
    return LINE_NONE;
}
