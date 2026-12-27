/* Wheel kinematics, ground pose, and axle rotation updates. */
#include "car_simulation.h"

/* Computes the ground plane under the car from wheel heights and updates its axes. */
extern "C" void updateGroundPoseFromWheels(CarState *car)
{
    int h[4];
    CarPhysics *physics = &car->physics;
    for (int i = 0; i < 4; ++i)
        h[i] = car->wheels[i].height >> 4;
    int left = h[0] + mulShift<12>(h[2] - h[0], physics->rearWeight);
    int right = h[1] + mulShift<12>(h[3] - h[1], physics->rearWeight);
    car->center[0] = car->position[0];
    car->center[1] = car->position[1];
    car->center[2] = (left + right) / 2;
    int pitch = ((h[0] + h[1]) - (h[2] + h[3])) / 2;
    car->groundPitch = ATAN2_Q12(pitch, physics->wheelbase);
    car->groundRoll = ATAN2_Q12(left - right, physics->track);
    buildOrientationAxesQ12(car->groundAxes[0], car->groundAxes[1], car->groundAxes[2],
                            car->groundPitch, car->groundRoll, car->yaw);
}

/* Scales wheel slip response from half strength at rest to full strength above 100 km/h. */
int computeWheelSpeedFactor(int speed)
{
    int scale = 4096;
    if (speed < 0)
        speed = -speed;
    if (speed < 100 * KMH) {
        scale = mulShiftWide<12>(speed, (4096 << 12) / (100 * KMH));
        scale = 2048 + ((scale << 11) >> 12);
    }
    return scale;
}

/* Combines body motion and yaw rate into each wheel's local velocity and slip gain. */
void computeWheelVelocities(CarState *car)
{
    int lateral[4], forward[4];
    CarPhysics *physics = &car->physics;
    int rate = mulShiftWide<19>(car->yawVelocity, TWO_PI);

    lateral[0] = lateral[1] = -mulShift<12>(physics->axleDistances[0], rate);
    lateral[2] = lateral[3] = mulShift<12>(physics->axleDistances[1], rate);
    forward[0] = -mulShift<12>(physics->halfTracks[0], rate);
    forward[1] = -forward[0];
    forward[2] = -mulShift<12>(physics->halfTracks[1], rate);
    forward[3] = -forward[2];
    for (unsigned int i = 0; i < 4; i++) {
        CarWheelState *wheel = &car->wheels[i];
        wheel->velocityX = car->speed + forward[i];
        wheel->velocityY = car->lateralSpeed + lateral[i];
        wheel->slipGain = computeWheelSpeedFactor(wheel->velocityX);
    }
}

/* Projects body velocity onto ground axes, updates display speed, and refreshes wheel velocities. */
void updateLocalAndWheelVelocities(CarState *car)
{
    int forward, lateral;
    lateral = forward = 0;
    for (int i = 0; i < 3; i++) {
        int v = car->velocity[i];
        forward += (long)car->groundAxes[0][i] * v >> 12;
        lateral += car->groundAxes[1][i] * v >> 12;
    }
    car->speed = forward;
    car->lateralSpeed = lateral;
    int magnitude = -forward;
    if (forward >= 0)
        magnitude = forward;
    int speed = (long)magnitude * (360 << 12) >> 24;
    car->displayedSpeed = speed;
    if (car->lapTopSpeed < car->displayedSpeed)
        car->lapTopSpeed = car->displayedSpeed;
    computeWheelVelocities(car);
}

/* Converts wheel velocities into rolling and axle speeds for active wheel groups. */
void updateWheelAndAxleSpeeds(CarState *car)
{
    int active[2];
    active[0] = active[1] = 0;
    int i;
    for (i = 0; i < 4; i++) {
        CarWheelState *wheel = &car->wheels[i];
        if (!wheel->flags) {
            active[i >> 1] = 1;
            int angle = wheel->steeringAngle & 4095;
            wheel->speed = mulShiftWide<12>(g_cosineTable[angle], wheel->velocityX)
                         - mulShiftWide<12>(g_sineTable[angle], wheel->velocityY);
        }
    }
    for (i = 0; i < 2; i++) {
        if (active[i] || !car->physics.transmission.differentials[i]) {
            int average = (car->wheels[2*i].speed + car->wheels[2*i+1].speed) / 2;
            car->axleSpeeds[i] =
                mulShiftWide<12>(car->physics.transmission.inverseTireRadii[i], average);
        }
    }
}

/* Integrates wheel rotation and updates local and axle speeds for one simulation step. */
void updateWheelSpinAndAxleSpeeds(RaceVehicle *vehicle, CarState *car)
{
    updateLocalAndWheelVelocities(car);
    updateWheelAndAxleSpeeds(car);
    for (int i = 0; i < 4; i++) {
        CarWheelState *wheel = &car->wheels[i];
        int distance = (long)vehicle->timeStep * wheel->speed >> 16;
        int rotation = distance * car->physics.transmission.inverseTireRadii[i >> 1] >> 12;
        short angle = wheel->rotation + mulShift<12>(rotation, INVERSE_TWO_PI);
        while (angle >= 4096)
            angle -= 4096;
        while (angle < 0)
            angle += 4096;
        wheel->rotation = angle;
    }
}
