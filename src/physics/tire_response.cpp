/* Per-step tire grip, slip angle calculation, and pre-control vehicle step preparation. */
#include "car_simulation.h"

/* The greatest force of each tire by its load, camber and ground. */
void updateTireGrip(CarState *car)
{
    CarPhysics *physics = &car->physics;
    CarWheelState *wheels = car->wheels;
    int leans[4];
    int lean = car->roll - car->groundRoll;
    leans[0] = leans[2] = -lean;
    leans[1] = leans[3] = lean;
    for (unsigned int i = 0; i < 4; ++i) {
        CarWheelState *wheel = &wheels[i];
        unsigned int axle = i / 2;
        CarTire *tire = &physics->tires[axle];
        int force = interpolateIntCurve(&tire->loadCurve, wheel->load);
        int angle = leans[i] + physics->cambers[axle];
        if (angle < 0)
            angle = -angle;
        int factor = interpolateCurve(&tire->camberCurve, angle);
        int grip = factor * force >> 12;
        int scale = physics->surfaceGrips[wheel->surface];
        wheel->grip = scale * grip >> 8;
    }
}

/* The angle counts fully from 10 km/h on and not at all below 1 km/h. */
extern "C" short computeWheelSlipAngle(short *strength, int x, int y)
{
    int value;
    if (x > 10 * KMH || x < -10 * KMH || y > 10 * KMH || y < -10 * KMH) {
        value = 4096;
    } else {
        int square = ((y * y) >> 12) + ((x * x) >> 12);
        int speed = (int)(sqrtf(square / 4096.0f) * 4096.0f);
        if (speed >= 10 * KMH)
            value = 4096;
        else if (speed <= KMH)
            value = 0;
        else
            value = ((speed - KMH) * ((4096 << 12) / (9 * KMH))) >> 12;
    }
    *strength = value;
    if (!value)
        return 0;
    return (short)ATAN2_Q12(-y, x);
}

/* Updates slip angle and speed-based slip strength for all four wheels. */
extern "C" void updateWheelSlipAnglesAndWeights(CarState *car)
{
    CarWheelState *wheels = car->wheels;
    for (unsigned int i = 0; i < 4; ++i)
        wheels[i].slipAngle = computeWheelSlipAngle(&wheels[i].slipStrength, wheels[i].velocityX,
                                                    wheels[i].velocityY);
}

/* Decrements step timers and updates time step, aero, engine torque/drag, tire grip, and slip angles. */
extern "C" void prepareVehicleStep(RaceVehicle *vehicle)
{
    CarPhysics *physics = &vehicle->state.physics;
    CarState *car = &vehicle->state;
    car->countdownActive = 0;
    if (car->impactTimer)
        --car->impactTimer;
    if (car->startDelay)
        --car->startDelay;
    updateVehicleTimeStep(vehicle);
    updateAerodynamicForces(vehicle, car);
    car->engineTorque =
        interpolateIntCurve(&vehicle->state.physics.engine.torque, car->engineSpeed);
    car->engineDrag = (int)(((long)physics->engine.brakeSlope * car->engineSpeed) >> 12);
    updateTireGrip(car);
    updateWheelSlipAnglesAndWeights(car);
}
