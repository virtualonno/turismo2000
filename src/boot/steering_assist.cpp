#include "car_simulation.h"

/* How much less the car turns than its steering asks for, and how much it slides. */
extern "C" void updateYawDeficitAndLateralSlip(CarState *car)
{
    CarPhysics *physics = &car->physics;
    if (car->speed <= 0)
        return;
    int steer = car->steeringAngle;
    int yaw = car->yawVelocity;
    if (steer * yaw >= 0) {
        if (steer < 0) {
            steer = -steer;
            yaw = -yaw;
        }
        int speed = (long)car->speed * g_sineTable[steer & 4095] >> 12;
        int limit = ((long)speed << 12) / (physics->wheelbase * TWO_PI >> 12);
        if (limit && yaw < (limit << 7))
            car->yawDeficit = 4096 - (int)(((long)yaw << 12) / (limit << 7));
    }
    int angle = ATAN2_Q12(-car->lateralSpeed, car->speed);
    if (!angle)
        return;
    if (angle > 0) {
        if (car->yawVelocity > 0)
            return;
    } else {
        if (car->yawVelocity < 0)
            return;
        angle = -angle;
    }
    if (car->speed < 0)
        return;
    approximateDistance2D(car->speed, car->lateralSpeed);
    int slip = (long)angle * car->speed >> 14;
    if (slip < 0)
        return;
    if (slip > 4096)
        slip = 4096;
    car->lateralSlip = slip;
}

/* 1 up to the threshold and falling by the scale beyond it. */
extern "C" int computeThresholdFalloff(int value, int scale, int threshold)
{
    int excess = value;
    if (excess < 0)
        excess = -excess;
    excess -= threshold;
    if (excess < 0)
        return 4096;
    excess = excess * scale >> 12;
    if (excess > 4096)
        return 0;
    return 4096 - excess;
}

extern "C" void applyPlayerDrivingAids(CarState *car)
{
    CarPhysics *physics = &car->physics;
    if (physics->tractionScale) {
        int threshold = computeThresholdFalloff(car->lateralLoad, physics->tractionScale, 1024);
        int reduction;
        if (!car->gear)
            reduction = 0;
        else
            reduction = car->countersteer * physics->tractionBias >> 12;
        applyTractionControl(car, physics->tractionGain, threshold, reduction);
    }
    applyBrakeControl(car, physics->stabilityGain, physics->stabilityThreshold);
}

extern "C" void applyAiDrivingAids(CarState *car)
{
    AiDriverSettings *settings = &car->aiSettings;
    int threshold = computeThresholdFalloff(car->lateralLoad, settings->tractionScale,
                                            settings->tractionThreshold);
    applyTractionControl(car, settings->tractionGain, threshold, 0);
    applyBrakeControl(car, settings->stabilityGain, settings->stabilityThreshold);
}

extern "C" void updateDrivingAids(RaceVehicle *vehicle)
{
    CarState *car = &vehicle->state;
    updateYawDeficitAndLateralSlip(car);
    switch (car->controlMode) {
    case CONTROL_PLAYER:
        if (!car->drivingMode || car->startDelay)
            applyPlayerDrivingAids(car);
        else
            applyAiDrivingAids(car);
        break;
    case CONTROL_AI:
        applyAiDrivingAids(car);
        break;
    }
}
