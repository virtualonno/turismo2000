#include "c_library.h"
#include "car_simulation.h"
#include "ee_fpu.h"
#include "ee_mmi.h"
#include "enemy_lines.h"
#include "fixed_point.h"
#include "race.h"

extern "C" int getCourseLengthFixed(const RaceSimulation *race)
{
    return (unsigned int)(race->course->getLength() * 65536.0f);
}

/* The end of a sector, or -1 for the last one, which ends at the start line. */
extern "C" int getSectorDistance(const RaceSimulation *race, int sector)
{
    int last = RACE_SECTORS - 2;
    if (sector > last)
        return -1;
    return getCourseLengthFixed(race) * (sector + 1) / RACE_SECTORS;
}

extern "C" void initializeSimulationSettings(RaceSimulation *race, int reset)
{
    race->settings = g_defaultRaceSettings;
    configureGapTimeScaling(race, 1);
    resetRaceTiming(race);
}

void resetRaceProgress(RaceSimulation *race, int reset)
{
    initializeCollisionCache(race);
    initializeRacePositions(race);
    updateRacePositions(race);
}

static int g_angleTablesReady = 0;

/* The parts of a CourseVector, without a way through memory. */

static inline float vectorX(CourseVector v)
{
    return eeLowWordToFloat(v);
}

static inline float vectorY(long xy)
{
    return eeIntBitsToFloat((int)(xy >> 32));
}

/* Leaves the lower half, x and y, in XY. */
static inline float vectorZ(CourseVector v, long &xy)
{
    return eeUnpackUpperDoubleToFloat(v, &xy);
}

extern "C" void initializeRaceSimulation(RaceSimulation *race, RaceContext *context)
{
    int i;
    if (!g_angleTablesReady) {
        for (i = 0; i < 4096; ++i) {
            float angle = i * 3.14159265f / 2048.0f;
            g_sineTable[i] = (int)(sinf(angle) * 4096.0f);
            g_cosineTable[i] = (int)(cosf(angle) * 4096.0f);
        }
        g_angleTablesReady = 1;
    }

    memset(race, 0, sizeof(*race));
    race->context = context;
    race->course = context->course;
    initializeEnemyLines(race, race->course->enemyLines);
    initializeSimulationSettings(race, 1);
    race->vehicleCount = context->entries->count;
    race->player = 0;
    i = 0;
    if (race->vehicleCount > 0) {
        RaceVehicle *vehicle = race->vehicles;
        do {
            RaceEntryCar *entry = context->entries->cars[i];
            clearRaceVehicle(vehicle);
            /* The cars of the computer start in front of the player. */
            int position, variant, shiftMode, controlMode, spec;
            if (context->entries->cars[i]->input) {
                position = race->vehicleCount - 1;
                controlMode = CONTROL_PLAYER;
                variant = entry->variant;
                shiftMode = entry->transmission;
                spec = 2 * i + variant;
            } else {
                if (i == race->player)
                    position = race->vehicleCount - 1;
                else
                    position = i - (i > race->player);
                controlMode = CONTROL_AI;
                shiftMode = variant = 0;
                spec = 2 * i;
            }
            CourseVector start = context->course->getStartPosition(position);
            int x = (int)(vectorX(start) * 4096.0f);
            long xy;
            int y = -(int)(vectorZ(start, xy) * 4096.0f);
            int z = (int)(vectorY(xy) * 4096.0f);
            int heading = (int)(context->course->getStartHeading() * 4096.0f / 6.2831853f);
            CarSpec *specs = g_raceCarSpecs;
            initializeRaceVehicle(vehicle, &specs[spec], 0, x, y, z, heading, controlMode,
                                  shiftMode, 0, variant, i, 0, race, context);
            ++vehicle;
        } while (++i < race->vehicleCount);
    }
    resetRaceProgress(race, 1);
}

extern "C" void stepRaceSimulation(RaceSimulation *race)
{
    int i;
    for (i = 0; i < race->vehicleCount; ++i)
        updateVehicleControlsAndForces(&race->vehicles[i]);
    updateCarCollisions(race);
    for (i = 0; i < race->vehicleCount; ++i)
        updateVehicleMotionAndOrientation(&race->vehicles[i]);
    updateRaceTrackProgress(race);
    advanceRaceClock(race);
    updateRacePositions(race);
    if (!race->settings.scaleByNeighbour) {
        for (i = 0; i < race->vehicleCount; ++i) {
            if (i != race->player)
                adjustTimeScaleForGap(race, &race->vehicles[race->player].getState(),
                                      &race->vehicles[i].getState());
        }
    } else {
        /* From the player on, each car follows the pace of the next one. */
        int position = race->vehicles[race->player].state.racePosition;
        for (i = 0; i < position - 1; ++i)
            adjustTimeScaleForGap(race, &race->vehicles[race->order[i + 1]].state,
                                  &race->vehicles[race->order[i]].state);
        for (i = position; i < race->vehicleCount; ++i)
            adjustTimeScaleForGap(race, &race->vehicles[race->order[i - 1]].state,
                                  &race->vehicles[race->order[i]].state);
    }
    for (i = 0; i < race->vehicleCount; ++i)
        updateVehicleVibration(&race->vehicles[i]);
}

/* In milliseconds. */
int getCurrentLapTime(RaceVehicle *vehicle)
{
    unsigned int time = vehicle->race->clock / 3;
    return time - vehicle->state.lapStartTime;
}

#include "car_specs_data.inc"

/* 4096 steps to a turn, 1.0 = 4096; populated on first race init. */
short g_sineTable[4096] = { 0 };
short g_cosineTable[4096] = { 0 };
