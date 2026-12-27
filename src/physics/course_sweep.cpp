/* Corner-to-corner wall sweeps for vehicle collision detection. */
#include "car_simulation.h"
#include "race_course.h"

/* Follows the four corners of the car from their last to their current places. Returns a bit
   for each one that hit a wall, and stores the direction of the wall that was hit most
   squarely. */
/* Trace all four corner motions and select the earliest wall contact and direction. */
extern "C" int probeCornerWallHits(RaceCourse *course, CarState *car, int *fraction, int *corner)
{
    CourseWallQuery queries[4];
    int current = car->cornerBufferIndex;
    unsigned int i;
    int hit;
    int x, z;
    for (i = 0; i < 4; ++i) {
        CourseWallQuery &query = queries[i];
        int *from = car->corners[0][4 * (1 - current) + i];
        int *to = car->corners[0][4 * current + i];
        x = from[0] << 4;
        z = from[1] << 4;
        z = -z;
        query.start[0] = x;
        query.start[1] = 0;
        query.start[2] = z;
        int toX = to[0], toY = to[1];
        x = toX << 4;
        z = toY << 4;
        z = -z;
        query.end[0] = x;
        query.end[1] = 0;
        query.end[2] = z;
        course->traceWalls(&query);
    }

    int mask = 0;
    int least = 4096;
    int index = 0;
    int bit = 1;
    for (i = 0; i < 4; ++i) {
        CourseWallQuery &query = queries[i];
        hit = (short)query.fraction;
        if (hit != 4096) {
            mask |= bit;
            if (hit < least) {
                least = hit;
                index = i;
            }
        }
        bit <<= 1;
    }
    *corner = index;
    *fraction = least;
    if (!mask)
        return 0;
    car->wallDirection[0] = queries[index].directionX;
    car->wallDirection[1] = queries[index].directionY;
    return mask;
}
