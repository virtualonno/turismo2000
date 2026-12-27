#include "car_setup.h"

/* Builds player CarPhysics from the stock (even-indexed) CarSpec row for a model. */
extern "C" void buildCarPhysicsForModel(CarPhysics *physics, int model)
{
    buildCarPhysicsFromSpec(physics, &g_raceCarSpecs[model * 2], CONTROL_PLAYER, 0, 0,
                            &g_defaultRaceSettings);
}
