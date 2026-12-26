#include "car_simulation.h"

/* Eases the throttle as far as the driven wheels spin beyond the slip of the greatest force. */
extern "C" void applyTractionControl(CarState *car, int gain, int threshold, int reduction)
{
    if (car->driveState != DRIVE_ENGAGED || car->engineTorque <= 0 || !car->throttleDemand)
        return;
    int slip = 4096;
    CarPhysics *physics = &car->physics;
    int limit = 4096;
    for (int i = 0; i < 2; ++i) {
        switch (car->physics.transmission.driveType) {
        case DRIVE_REAR: case DRIVE_REAR_CONTROLLED:
            if (!i)
                continue;
            break;
        case DRIVE_FRONT:
            if (i == 1)
                continue;
            break;
        }
        for (int j = 0; j < 2; ++j) {
            int k = i * 2 + j;
            int value = car->wheels[k].slip;
            if (car->wheels[k].load && value < slip) {
                slip = value;
                limit = physics->tires[i].slipForces.drivingPeak;
            }
        }
    }
    limit = limit * threshold >> 12;
    int excess = slip - limit;
    int scale = gain * (4096 - reduction) >> 12;
    int throttle = 4096 + mulShift<12>(excess, scale);
    if (throttle < 0)
        throttle = 0;
    else if (throttle > 4096)
        throttle = 4096;
    car->throttleDemand = throttle * car->throttleDemand >> 12;
}
