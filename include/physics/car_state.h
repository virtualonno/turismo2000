#ifndef CAR_STATE_H
#define CAR_STATE_H

#include "car_body_state.h"
#include "race_input.h"

class RaceContext;
struct RaceSimulation;

/* A car of the simulation. */
struct RaceVehicle {
    RaceContext *context;
    RaceSimulation *race;
    RaceCourse *course;
    RaceInput *input;               /* 0 if the computer drives */
    int timeStep;
    CarSpec spec;                   /* used nowhere: the cars take theirs from g_raceCarSpecs */
    CarState state;
    float position[3];              /* for drawing, with y upwards and z against the state's y */
    float previousPosition[3];
    float groundPosition[3];
    CourseHeightQuery probes[4];    /* under the wheels */

    CarState &getState() { return state; }
};

/* A vehicle as some loops hold it, which keeps the compiler from assuming what
   the pointer cannot reach. */
struct VehicleRef {
    RaceVehicle *vehicle;
    CarState *getState() const { return &vehicle->state; }
};

#endif
