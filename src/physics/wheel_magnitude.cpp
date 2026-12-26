#include "car_body_state.h"

/* By 50 m/s. */
extern "C" void updateWheelGroundSpeeds(CarState *car)
{
    CarWheelState *wheel = car->wheels;
    for (int i = 3; i >= 0; --i, ++wheel) {
        int value = ((long)approximateDistance2D(wheel->velocityX, wheel->velocityY) * 82) >> 12;
        if (value > 4096)
            value = 4096;
        wheel->groundSpeed = value;
    }
}
