/* Inter-car proximity sector marking, AI closing throttle cuts, and slipstream accumulation. */
#include "car_simulation.h"
#include "enemy_lines.h"

/* Clears a car's slipstream, AI throttle cut, and all eight proximity zone flags. */
extern "C" void resetCarProximityState(CarState *car)
{
    car->slipstream = 0;
    car->throttleCut = 0;
    for (int i = 0; i < PROXIMITY_COUNT; ++i)
        car->proximity[i] = 0;
}

/* Marks primary (2) and adjacent (1) proximity zones around a car from local (x, y) offsets. */
extern "C" void markCarProximityZones(CarState *car, int x, int y, int front, int rear, int width)
{
    if (x > front) {
        if (y < -width / 2)
            car->proximity[PROXIMITY_FRONT_LEFT] = 2;
        else if (y > width / 2)
            car->proximity[PROXIMITY_FRONT_RIGHT] = 2;
        else {
            car->proximity[PROXIMITY_FRONT] = 2;
            if (y > 0)
                car->proximity[PROXIMITY_FRONT_RIGHT] = 1;
            else
                car->proximity[PROXIMITY_FRONT_LEFT] = 1;
        }
    } else if (x < -rear) {
        if (y < -width / 2)
            car->proximity[PROXIMITY_REAR_LEFT] = 2;
        else if (y > width / 2)
            car->proximity[PROXIMITY_REAR_RIGHT] = 2;
        else {
            car->proximity[PROXIMITY_REAR] = 2;
            if (y > 0)
                car->proximity[PROXIMITY_REAR_RIGHT] = 1;
            else
                car->proximity[PROXIMITY_REAR_LEFT] = 1;
        }
    } else if (y < 0) {
        car->proximity[PROXIMITY_LEFT] = 2;
        if (x > 0)
            car->proximity[PROXIMITY_FRONT_LEFT] = 1;
        else
            car->proximity[PROXIMITY_REAR_LEFT] = 1;
    } else {
        car->proximity[PROXIMITY_RIGHT] = 2;
        if (x > 0)
            car->proximity[PROXIMITY_FRONT_RIGHT] = 1;
        else
            car->proximity[PROXIMITY_REAR_RIGHT] = 1;
    }
}

/* Updates mutual proximity zones, AI closing-speed throttle cuts, and wake slipstream for a car pair. */
extern "C" int updateCarPairProximity(CarState *car1, CarState *car2)
{
    CarPhysics *physics1 = &car1->physics;
    CarPhysics *physics2 = &car2->physics;
    int offset[3];
    int relative[3];
    int forward1, side1, forward2, side2;
    int front1, rear1, width1;
    int front2, rear2, width2;
    int height1, height2;
    int distance;

    if (car1->disabled != 0 || car2->disabled != 0) {
        return 0;
    }
    if (car1->line == LINE_PIT_STOP || car2->line == LINE_PIT_STOP) {
        return 0;
    }
    if ((car1->lapFlags & LAP_IN_PIT_LANE) != (car2->lapFlags & LAP_IN_PIT_LANE)) {
        return 0;
    }

    distance = approximateDistance3D(car1->position[0] - car2->position[0],
                                     car1->position[1] - car2->position[1],
                                     car1->position[2] - car2->position[2]);
    if (distance > 100 << 12) {
        return 0;
    }

    height1 = physics1->height;
    height2 = physics2->height;
    for (int i = 0; i < 3; i++) {
        offset[i] = car2->position[i] - car1->position[i];
    }
    if (offset[2] < -(height2 + (5 << 12)) || offset[2] > height1 + (5 << 12)) {
        return 0;
    }

    forward1 = side1 = forward2 = side2 = 0;
    for (int i = 0; i < 3; i++) {
        forward1 += mulShift<12>(car1->axes[0][i], offset[i]);
        side1 += mulShift<12>(car1->axes[1][i], offset[i]);
        forward2 -= mulShift<12>(car2->axes[0][i], offset[i]);
        side2 -= mulShift<12>(car2->axes[1][i], offset[i]);
    }

    front1 = physics1->frontExtent;
    rear1 = physics1->rearExtent;
    width1 = physics1->width;
    front2 = physics2->frontExtent;
    rear2 = physics2->rearExtent;
    width2 = physics2->width;

    if (distance <= 20 << 12) {
        int frontSpan = front1 + rear2;
        int rearSpan = rear1 + front2;
        int totalWidth = width1 + width2;

        markCarProximityZones(car1, forward1, side1, frontSpan, rearSpan, totalWidth);
        markCarProximityZones(car2, forward2, side2, rearSpan, frontSpan, totalWidth);

        for (int i = 0; i < 3; i++) {
            int firstVelocity = car1->velocity[i];
            int secondVelocity = car2->velocity[i];
            relative[i] = secondVelocity - firstVelocity;
        }

        if (car1->controlMode != CONTROL_PLAYER || car1->drivingMode != AI_MODE_NORMAL) {
            int gap = forward1 - rear2 - front1;
            if (gap > 0) {
                int w = width1 + width2;
                if (-w < side1 && side1 < w) {
                    int closing = 0;
                    for (int i = 0; i < 3; i++) {
                        closing += mulShiftWide<12>(car1->axes[0][i], relative[i]);
                    }
                    if (closing < -36 * KMH) {
                        car1->throttleCut = 4096;
                    } else if (closing < -KMH) {
                        if ((gap << 12) / -closing < 3 << 12) {
                            car1->throttleCut = 2048;
                        }
                    }
                    if (car1->throttleCut == 0 && gap < 2 << 12) {
                        car1->throttleCut = 1024;
                    }
                }
            }
        }

        if (car2->controlMode != CONTROL_PLAYER || car2->drivingMode != AI_MODE_NORMAL) {
            int gap = forward2 - rear1 - front2;
            if (gap > 0) {
                int w = width1 + width2;
                if (-w < side2 && side2 < w) {
                    int closing = 0;
                    for (int i = 0; i < 3; i++) {
                        closing -= mulShiftWide<12>(car2->axes[0][i], relative[i]);
                    }
                    if (closing < -36 * KMH) {
                        car2->throttleCut = 4096;
                    } else if (closing < -KMH) {
                        if (-((gap << 12) / closing) < 3 << 12) {
                            car2->throttleCut = 2048;
                        }
                    }
                    if (car2->throttleCut == 0 && gap < 2 << 12) {
                        car2->throttleCut = 1024;
                    }
                }
            }
        }
    }

    /* The slipstream behind a car that does more than 100 km/h is as long as the way it goes in
       a second. The heading of the car behind does not count, and the effect of several cars
       adds up to at most 1.0. */
    if (car1->slipstream != 4096) {
        int speed = car2->speed;
        if (speed > 100 * KMH && forward2 < 0 && forward2 > -speed && side2 > -width2 &&
            side2 < width2) {
            int wake = ((long)(speed + forward2) << 12) / car2->speed;
            car1->slipstream += wake;
            if (car1->slipstream > 4096) {
                car1->slipstream = 4096;
            }
        }
    }

    if (car2->slipstream != 4096) {
        int speed = car1->speed;
        if (speed > 100 * KMH && forward1 < 0 && forward1 > -speed && side1 > -width1 &&
            side1 < width1) {
            int wake = ((long)(speed + forward1) << 12) / car1->speed;
            car2->slipstream += wake;
            if (car2->slipstream > 4096) {
                car2->slipstream = 4096;
            }
        }
    }

    return 0;
}
