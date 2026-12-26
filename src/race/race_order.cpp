#include "race_simulation.h"

extern "C" int getAdjustedLap(const CarState *car)
{
    int lap = car->lap;
    if (car->lapFlags & LAP_BEFORE_START)
        --lap;
    return lap;
}

extern "C" void getCarProgressDifference(const RaceSimulation *race, const CarState *a,
                                         const CarState *b, int *laps, int *distance)
{
    int lap = getAdjustedLap(a) - getAdjustedLap(b);
    int gap = a->linePosition - b->linePosition;
    if (lap > 0 && gap < 0) {
        --lap;
        gap += getCourseLengthFixed(race);
    } else if (lap < 0 && gap > 0) {
        /* The length is added here too. Until both cars have crossed the line, the gap of the
           one behind has the wrong sign. */
        ++lap;
        gap += getCourseLengthFixed(race);
    }
    *laps = lap;
    *distance = gap;
}

extern "C" int compareCarProgress(const CarState *a, const CarState *b)
{
    int lapA = getAdjustedLap(a);
    int lapB = getAdjustedLap(b);
    if (lapA > lapB)
        return 1;
    if (lapA < lapB)
        return -1;
    if (!(b->finished | a->finished)) {
        if (a->linePosition > b->linePosition)
            return 1;
        if (a->linePosition < b->linePosition)
            return -1;
    } else if (b->finished && a->finished) {
        int diff = b->lapStartTime - a->lapStartTime;
        if (diff < 0)
            return -1;
        if (diff > 0)
            return 1;
    } else {
        if (b->finished)
            return 1;
        return -1;
    }
    return 0;
}

extern "C" void updateRacePositions(RaceSimulation *race)
{
    int i;
    for (i = 1; i < race->vehicleCount; ++i) {
        int car = race->order[i];
        int j = i - 1;
        while (j >= 0 && compareCarProgress(&race->vehicles[race->order[j]].state,
                                            &race->vehicles[car].state) < 0) {
            race->order[j+1] = race->order[j];
            --j;
        }
        race->order[j+1] = car;
    }
    for (i = 0; i < race->vehicleCount; ++i)
        race->vehicles[race->order[i]].state.racePosition = i + 1;
}

extern "C" void initializeRacePositions(RaceSimulation *race)
{
    int empty = -1;
    int i;
    for (i = 5; i >= 0; --i)
        race->order[i] = empty;
    i = 0;
    if (race->vehicleCount > 0) {
        RaceVehicle *car = race->vehicles;
        do {
            car->state.racePosition = i + 1;
            race->order[i] = i;
            ++car;
        } while (++i < race->vehicleCount);
    }
}
