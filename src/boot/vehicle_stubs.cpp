#include "car_simulation.h"

int getRaceModeRuleClass(void)
{
    return 0;
}

extern "C" int getCarModeRuleClass(CarState *)
{
    return 0;
}

extern "C" int isCarInTimedMode(void)
{
    return 0;
}

extern "C" int isOutsideTimedModes(void)
{
    return 0;
}
