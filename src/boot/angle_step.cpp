#include "car_state.h"

extern int g_headingSpring, g_headingDamping;

/* The camera behind the car follows the direction of the car like a weight on a damped spring.
   The step is 1/60 s, whatever the time of the car itself does. */
extern "C" void updateSmoothedYawAndPitch(CarState *car)
{
    int timeStep = FRAME_TIME;
    int spring = g_headingSpring;
    int damping = g_headingDamping;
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
