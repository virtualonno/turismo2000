#include "car_simulation.h"
#include "race_simulation.h"

/* Converts RaceSettings rubber-banding thresholds and percentages into Q16/Q12 GapScale. */
extern "C" void configureGapTimeScaling(RaceSimulation *race, int enabled)
{
    if (enabled) {
        race->gapScale.slowdownStart = race->settings.slowdownStart << 16;
        race->gapScale.slowdownFull = race->settings.slowdownFull * (10 << 16);
        race->gapScale.slowdown = (race->settings.slowdownPercent << 12) / 100;
        race->gapScale.boostStart = race->settings.boostStart << 16;
        race->gapScale.boostFull = race->settings.boostFull * (10 << 16);
        race->gapScale.boost = (race->settings.boostPercent << 12) / 100;
        int base = race->settings.basePercent;
        if (!base)
            base = 100;
        race->gapScale.base = (base << 12) / 100;
    } else {
        race->gapScale.slowdownStart = 0;
        race->gapScale.slowdownFull = 0;
        race->gapScale.slowdown = 0;
        race->gapScale.boostStart = 0;
        race->gapScale.boostFull = 0;
        race->gapScale.boost = 0;
        race->gapScale.base = 4096;
    }
}

/* Computes Q12 catch-up timeScale boost for a trailing car in two-car pair scaling. */
extern "C" void setPairCatchupScale(GapScale *gap, CarState *, CarState *car, int laps,
                                    int distance)
{
    int scale;
    if ((car->lapFlags & LAP_IN_PIT_LANE) || laps < 0)
        scale = 4096;
    else if (laps > 0 || distance >= gap->boostFull)
        scale = 4096 + gap->boost;
    else if (distance > gap->boostStart) {
        int fraction = ((long)(distance - gap->boostStart) << 12) /
                       (gap->boostFull - gap->boostStart);
        scale = 4096 + ((gap->boost * fraction) >> 12);
    } else
        scale = 4096;
    car->timeScale = scale;
}

/* Applies symmetric catch-up timeScale boosts between two cars from their progress gap. */
extern "C" void applyPairCatchupScales(RaceSimulation *race, CarState *first, CarState *second)
{
    int laps, distance;
    if (!race->gapScale.boost)
        return;
    getCarProgressDifference(race, first, second, &laps, &distance);
    setPairCatchupScale(&race->gapScale, first, second, laps, distance);
    setPairCatchupScale(&race->gapScale, second, first, -laps, -distance);
}

/* Computes Q12 timeScale boost for a trailing car outside the pit lane. */
extern "C" void setTrailingTimeScale(GapScale *gap, CarState *car, int laps, int distance)
{
    int scale;
    if (car->lapFlags & LAP_IN_PIT_LANE)
        scale = 4096;
    else if (laps > 0 || distance >= gap->boostFull)
        scale = 4096 + gap->boost;
    else if (distance > gap->boostStart) {
        int fraction = ((long)(distance - gap->boostStart) << 12) /
                       (gap->boostFull - gap->boostStart);
        scale = 4096 + ((gap->boost * fraction) >> 12);
    } else
        scale = 4096;
    car->timeScale = scale;
}

/* Computes Q12 timeScale slowdown for a leading car based on its lead gap. */
extern "C" void setLeadingTimeScale(GapScale *gap, CarState *car, int laps, int distance)
{
    int scale;
    if (laps > 0 || distance >= gap->slowdownFull)
        scale = 4096 - gap->slowdown;
    else if (distance > gap->slowdownStart) {
        int fraction = ((long)(distance - gap->slowdownStart) << 12) /
                       (gap->slowdownFull - gap->slowdownStart);
        scale = 4096 - ((gap->slowdown * fraction) >> 12);
    } else
        scale = 4096;
    car->timeScale = scale;
}

/* Adjusts an unfinished car's timeScale against a reference neighbour using GapScale. */
extern "C" void adjustTimeScaleForGap(RaceSimulation *race, CarState *neighbour, CarState *car)
{
    int laps, distance, trailing;
    if (car->finished)
        return;

    getCarProgressDifference(race, neighbour, car, &laps, &distance);
    if (laps > 0)
        trailing = 1;
    else if (laps < 0)
        trailing = 0;
    else
        trailing = distance > 0;

    if (trailing) {
        if (!race->gapScale.boost) {
            car->timeScale = race->gapScale.base;
            return;
        }
        setTrailingTimeScale(&race->gapScale, car, laps, distance);
    } else {
        if (!race->gapScale.slowdown) {
            car->timeScale = race->gapScale.base;
            return;
        }
        setLeadingTimeScale(&race->gapScale, car, -laps, -distance);
    }
    car->timeScale = (race->gapScale.base * car->timeScale) >> 12;
}

/* Derives vehicle->timeStep and car->inverseTimeStep from car->timeScale. */
extern "C" void updateVehicleTimeStep(RaceVehicle *vehicle)
{
    CarState *car = &vehicle->state;
    int scale = car->timeScale;
    vehicle->timeStep = (scale * FRAME_TIME) >> 12;
    car->inverseTimeStep = (FRAME_RATE << 24) / scale;
}
