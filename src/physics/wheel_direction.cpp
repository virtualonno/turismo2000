#include "car_simulation.h"

extern "C" void updateWheelSteerDirections(CarState *car)
{
    CarPhysics *physics = &car->physics;
    int steer = car->steeringAngle;
    if (steer >= 0) {
        car->wheels[0].steeringAngle = steer * physics->innerSteeringScale >> 12;
        car->wheels[1].steeringAngle = steer * physics->outerSteeringScale >> 12;
    } else {
        car->wheels[0].steeringAngle = -(-steer * physics->outerSteeringScale >> 12);
        car->wheels[1].steeringAngle = -(-steer * physics->innerSteeringScale >> 12);
    }
    car->wheels[2].steeringAngle = 0;
    car->wheels[3].steeringAngle = 0;
    for (int i = 0; i < 2; i++) {
        short toe = physics->toes[i];
        car->wheels[i * 2].steeringAngle -= toe;
        car->wheels[i * 2 + 1].steeringAngle += toe;
    }
    for (unsigned int i = 0; i < 4; i++) {
        car->drives[i].cosine = g_cosineTable[car->wheels[i].steeringAngle & 4095];
        car->drives[i].sine = g_sineTable[car->wheels[i].steeringAngle & 4095];
    }
}

extern "C" void computeMotionDelta(RaceVehicle *vehicle, CarState *car)
{
    int *delta = car->motionDelta;
    int *out = delta;
    int *in = car->velocity;
    for (int i = 2; i >= 0; --i)
        *out++ = mulShift<16>(*in++, vehicle->timeStep);
    delta[3] = mulShiftWide<23>(car->yawVelocity, vehicle->timeStep);
}

extern "C" void computeScaledMotionDelta(RaceVehicle *vehicle, CarState *car, int *delta,
                                         int weight)
{
    int *out = delta;
    int *in = car->velocity;
    for (int i = 2; i >= 0; --i)
        *out++ = mulShift<16>(vehicle->timeStep, mulShift<12>(weight, *in++));
    delta[3] = mulShiftWide<23>(vehicle->timeStep, mulShiftWide<12>(weight, car->yawVelocity));
}

extern "C" void updateVehicleForces(RaceVehicle *vehicle)
{
    CarState *state = &vehicle->state;
    updateWheelSteerDirections(state);
    updateLongitudinalSlipRatios(state);
    updateDrivingAids(vehicle);
    updateDrivetrainAndTireForces(vehicle, state);
    computeMotionDelta(vehicle, state);
}
