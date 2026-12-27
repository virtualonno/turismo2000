#include "car_body_state.h"

/* Normalizes each wheel's horizontal ground speed by 50 m/s (clamped to Q12 unity 4096). */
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
