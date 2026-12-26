#include "car_setup.h"
#include "car_simulation.h"

/* The usual version of the car. */
extern "C" void buildCarPhysicsForModel(CarPhysics *physics, int model)
{
    buildCarPhysicsFromSpec(physics, &g_raceCarSpecs[model * 2], CONTROL_PLAYER, 0, 0,
                            &g_defaultRaceSettings);
}
