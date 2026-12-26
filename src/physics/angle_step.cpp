#include "car_state.h"

static int g_headingSpring[2] __attribute__((aligned(8))) = { 30 << 12, 100 << 12 };
static int g_headingDamping[2] = { 10 << 12, 20 << 12 };

/* The camera behind the car follows the direction of the car like a weight on a damped spring.
   The step is 1/60 s, whatever the time of the car itself does. */
extern "C" void updateSmoothedYawAndPitch(CarState *car)
{
    int timeStep = FRAME_TIME;
    int spring = g_headingSpring[0];
    int damping = g_headingDamping[0];
    int yawAcceleration = dotQ12(getAngleDifference(car->yaw, car->cameraReferenceYaw), spring,
                                 car->cameraYawRate, -damping);
    int mean = (car->cameraAcceleration + yawAcceleration) / 2;
    car->cameraAcceleration = yawAcceleration;
    car->cameraYawRate += mulShift<16>(timeStep, mean);
    car->cameraReferenceYaw += mulShift<16>(timeStep, car->cameraYawRate);
    car->cameraReferenceYaw = wrapSignedAngle(car->cameraReferenceYaw);
    car->cameraYaw = getAngleDifference(car->yaw, car->cameraReferenceYaw);

    int pitchSpring = 20 << 12;
    int pitchDamping = 10 << 12;
    int pitchAcceleration =
        dotQ12(getAngleDifference(car->pitch, car->cameraReferencePitch), pitchSpring,
               -car->cameraPitchRate, pitchDamping);
    car->cameraPitchRate += mulShift<16>(timeStep, pitchAcceleration);
    car->cameraReferencePitch += mulShift<16>(timeStep, car->cameraPitchRate);
    car->cameraReferencePitch = wrapSignedAngle(car->cameraReferencePitch);
    car->cameraPitch = getAngleDifference(car->pitch, car->cameraReferencePitch);
}
