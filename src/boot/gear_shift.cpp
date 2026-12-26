#include "car_simulation.h"

extern "C" void setCarGear(CarState *car, int gear)
{
    car->gear = gear;
}

extern "C" int selectGearForSpeed(CarState *car, int speed)
{
    CarTransmission *gears = &car->physics.transmission;
    if (speed < 0)
        return 0;
    if (gears->gearCount < 3)
        return 1;
    for (int i = 1; i < gears->gearCount; i++) {
        int rate = RPM(gears->redlineRpm - 500);
        int limit = ((long)rate << 12) / gears->wheelRatios[i];
        if (speed < limit)
            return i;
    }
    return gears->gearCount;
}

/* The gear to change to, or -1 to keep the gear. */
static inline int automaticShift(CarState *car, GearRequest *request)
{
    CarPhysics *physics = &car->physics;
    CarTransmission *gears = &physics->transmission;
    int gear = car->gear;
    if (car->shiftTimer) {
        car->shiftTimer--;
        return -1;
    }
    if (request->reverse)
        return gear ? 0 : -1;
    if (car->speed > KMH && gear == 0)
        return 1;
    if (car->throttleDemand && car->speed < KMH)
        return gear != 1 ? 1 : -1;
    if (!car->throttleDemand && car->speed < -KMH) {
        if (gear)
            return 0;
    } else if (gear > 0 && gear < gears->gearCount) {
        int rate = RPM(physics->engine.maximumRpm + 500);
        int limit = ((long)rate << 12) / gears->wheelRatios[gear];
        if (car->speed > limit)
            return gear + 1;
    }
    if (car->driveState != DRIVE_ENGAGED || gear == 0)
        return -1;
    int down, up;
    if (gear == 1) {
        if (gears->gearCount == 1)
            return -1;
        down = -20000;
        up = gears->redlineRpm;
    } else {
        up = gear < gears->gearCount ? gears->redlineRpm : 20000;
        down = gears->downshiftRpms[gear - 2];
        if (car->throttleDemand > 3072) {
            unsigned short minimum = gears->idleRpm + 500;
            down -= 500;
            if (down < minimum)
                down = minimum;
        }
    }
    int front = 0, rear = 0;
    switch (gears->driveType) {
    case DRIVE_FRONT: case DRIVE_FRONT_VISCOUS:
        front = 1;
        rear = 0;
        break;
    case DRIVE_REAR: case DRIVE_REAR_CLUTCH: case DRIVE_REAR_CONTROLLED:
        front = 0;
        rear = 1;
        break;
    case DRIVE_ALL: case DRIVE_ALL_LOCKING:
        front = 1;
        rear = 1;
        break;
    }
    if (car->rpm < down) {
        int next = car->gear - 1;
        for (int i = 0; i < 4; i++) {
            if (!front && i < 2)
                continue;
            if (!rear && i >= 2)
                break;
            if (!car->wheels[i].load)
                return -1;
            if (car->wheels[i].slip > physics->tires[i >> 1].slipForces.brakingPeak)
                return -1;
        }
        return next;
    }
    if (car->rpm > up) {
        int next = car->gear + 1;
        for (int i = 0; i < 4; i++) {
            if (!front && i < 2)
                continue;
            if (!rear && i >= 2)
                break;
            if (!car->wheels[i].load)
                return -1;
            short limit =
                -(car->wheels[i].slipGain * -physics->tires[i >> 1].slipForces.drivingPeak >> 12);
            if (car->wheels[i].slip < limit)
                return -1;
        }
        return next;
    }
    return -1;
}

static inline int manualShift(CarState *car, GearRequest *request)
{
    CarPhysics *physics = &car->physics;
    int gear = car->gear;
    if (request->reverse)
        return gear ? 0 : -1;
    if (!gear && car->throttleInput) {
        int selected = selectGearForSpeed(car, car->speed);
        return selected ? selected : 1;
    }
    if (car->shiftTimer) {
        if (!--car->shiftTimer && request->shift)
            car->shiftTimer = 1;
    } else {
        if (request->shift > 0 && gear < physics->transmission.gearCount) {
            car->shiftTimer = 1;
            return gear + 1;
        }
        if (request->shift < 0 && gear >= 2) {
            car->shiftTimer = 1;
            return gear - 1;
        }
    }
    return -1;
}

extern "C" int determineNextGear(CarState *car, GearRequest *request)
{
    if (car->startDelay)
        return car->gear == 1 ? -1 : 1;
    int mode = car->drivingMode ? SHIFT_AUTOMATIC : car->shiftMode;
    switch (mode) {
    case SHIFT_AUTOMATIC:
        return automaticShift(car, request);
    case SHIFT_MANUAL:
        return manualShift(car, request);
    }
    return -1;
}
