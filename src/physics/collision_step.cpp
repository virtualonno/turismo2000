#include "car_simulation.h"
#include "environment.h"
#include "race_simulation.h"

/* From the way that the corner at the wall has made in this step. */
void updateWallSlideSpeed(CarState *car)
{
    int x = car->wallDirection[0], y = car->wallDirection[1];
    int i = car->contactCorner, n = car->cornerBufferIndex;
    int dx = car->corners[n][i][0] - car->corners[1-n][i][0];
    int dy = car->corners[n][i][1] - car->corners[1-n][i][1];
    if (fixedSumProductsQ12(-y, dx, x, dy) <= 0) {
        int offset = fixedSumProductsQ12(x, dx, y, dy);
        int speed = offset * (2 * FRAME_RATE) / 4096;
        int threshold = 4096 / FRAME_RATE;
        if (speed > 64)
            speed = 64;
        else if (speed < -64)
            speed = -64;
        if (offset > threshold || offset < -threshold)
            car->wallSlideSpeed = speed;
        else
            car->wallSlideSpeed = 0;
    }
}

/* Advances position/yaw by delta, tests wall contact, and rewinds to the impact fraction on hit. */
extern "C" int advanceAndTestWallContact(RaceVehicle *vehicle, int *delta, int *remaining,
                                         int mode)
{
    CarState *car = &vehicle->state;
    int fraction;
    int corner = 0;
    int i;

    for (i = 0; i < 3; i++)
        car->position[i] += delta[i];
    car->yaw += delta[3];
    if (car->yaw >= 4096)
        car->yaw -= 4096;
    if (car->yaw <= -4096)
        car->yaw += 4096;
    if (mode != 1)
        car->cornerBufferIndex = 1 - car->cornerBufferIndex;
    computeCarWorldCorners(car);
    *remaining = 0;
    int hit = probeCornerWallHits(vehicle->course, car, &fraction, &corner);
    if (!hit)
        return 0;
    car->contactCorner = corner;
    switch (mode) {
    case 0:
        car->wallSlideSpeed = 0;
        /* fall through */
    case 1:
    case 2:
        updateWallSlideSpeed(car);
    }
    *remaining = fraction = 4096 - fraction;
    for (i = 0; i < 3; i++)
        car->position[i] -= fixedMulQ12(delta[i], fraction);
    car->yaw -= mulShift<12>(delta[3], fraction);
    if (car->yaw >= 4096)
        car->yaw -= 4096;
    if (car->yaw <= -4096)
        car->yaw += 4096;
    car->position[0] -= car->wallDirection[1] >> 4;
    car->position[1] += car->wallDirection[0] >> 4;
    if (mode)
        computeCarWorldCorners(car);
    return hit;
}

/* Leaves the car only the speed that it has along the wall. */
extern "C" void resolveWallImpact(RaceVehicle *vehicle, int *delta, int time, int mode)
{
    CarState *car = &vehicle->state;
    int remaining;
    int vx = car->velocity[0], vy = car->velocity[1];
    int x = car->wallDirection[0], y = car->wallDirection[1];
    int component = fixedSumProductsQ12(vx, x, vy, y);
    car->velocity[0] = fixedMulQ12(x, component);
    car->velocity[1] = fixedMulQ12(y, component);
    int speed = approximateDistance2D(vx, vy);
    if (car->velocity[2] > 4096 && speed > 0) {
        int ratio = fixedDivQ12(component, speed);
        car->velocity[2] = fixedMulQ12(car->velocity[2], ratio);
    }
    if (mode != 1) {
        component = approximateDistance2D(vx - car->velocity[0], vy - car->velocity[1]);
        car->impactStrength = 0;
        if (speed > 2 * KMH)
            car->impactStrength = (component * 41) >> 12;       /* by 100 m/s */
        int impact = component > g_wallImpactFullSpeed
                         ? 4096
                         : fixedDivQ12(component, g_wallImpactFullSpeed);
        if (car->wallImpact < impact) {
            car->wallImpact = impact;
            int scale = 4096 - fixedMulQ12(impact, 4096 - g_wallImpactSpeedRetention);
            int *v = car->velocity;
            for (int i = 2; i >= 0; --i, ++v)
                *v = fixedMulQ12(scale, *v);
        }
        computeScaledMotionDelta(vehicle, car, delta, time);
        advanceAndTestWallContact(vehicle, delta, &remaining, 1);
    }
}

/* Runs per-step wall contact, car-to-car collision resolution, proximity updates, and penalties. */
extern "C" void updateCarCollisions(RaceSimulation *race)
{
    int i, j;
    for (i = 0; i < race->vehicleCount; i++) {
        CarState *car = &race->vehicles[i].state;
        car->collisionFlags = 0;
        resetCarProximityState(car);
    }
    for (i = 0; i < race->vehicleCount; i++) {
        RaceVehicle *vehicle = &race->vehicles[i];
        CarState *car = &vehicle->state;
        int remaining;
        car->wallContactMask = advanceAndTestWallContact(vehicle, car->motionDelta, &remaining, 0);
        switch (car->wallContactMask) {
        case 0:
            car->wallImpact -= 22;
            if (car->wallImpact < 0)
                car->wallImpact = 0;
            car->impactStrength = 0;
            break;
        default:
            car->collisionFlags |= COLLISION_WALL;
            resolveWallImpact(vehicle, car->motionDelta, remaining, 0);
        }
    }
    updateAllCollisionCorners(race);
    detectCarPairCollisions(race);
    resolveCarCollisionImpulses(race);
    refreshImpactedCarCorners(race);
    computeCarOverlapCorrections(race);
    for (i = 0; i < race->vehicleCount; i++) {
        for (j = i + 1; j < race->vehicleCount; j++)
            updateCarPairProximity(&race->vehicles[i].state, &race->vehicles[j].state);
    }
    for (i = 0; i < race->vehicleCount; i++) {
        CarState *car = &race->vehicles[i].state;
        if (car->impactStrength) {
            if (car->impactStrength > 4096)
                car->impactStrength = 4096;
            if (getCarModeRuleClass(car) == 1 && !car->penaltyFlags &&
                car->impactStrength > 4096 / 6)
                car->penaltyFlags = 1;
            if (car->impactTimer < FRAME_RATE * 3 / 5)
                car->impactTimer = FRAME_RATE;
        }
    }
}
