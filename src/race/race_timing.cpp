#include "car_simulation.h"
#include "race_course.h"
#include "race_simulation.h"

extern "C" void resetRaceTiming(RaceSimulation *race)
{
    race->clock = 0;
    for (int i = 0; i < 4; ++i) {
        for (int j = 5; j >= 0; --j)
            race->sectorTimes[i][j] = NO_LAP_TIME;
        race->sectorLaps[i] = -1;
        race->sectorCounts[i] = 0;
        race->sectorFirsts[i] = 0;
    }
    race->rollingStart = 0;
}

extern "C" void recordSectorCrossing(RaceSimulation *race, int index, int lap, int sector,
                                     unsigned int time, unsigned int elapsed)
{
    if (lap > race->sectorLaps[sector]) {
        race->sectorLaps[sector] = lap;
        race->sectorCounts[sector] = 1;
        race->sectorFirsts[sector] = 0;
        race->sectorTimes[sector][0] = time;
        race->sectorCars[sector][0] = index;
    } else if (lap == race->sectorLaps[sector]) {
        int place;
        if (race->sectorCounts[sector] == race->sectorFirsts[sector]) {
            place = race->sectorFirsts[sector];
        } else {
            place = race->sectorCounts[sector];
            for (int j = place; j > race->sectorFirsts[sector]; --j) {
                if (time >= race->sectorTimes[sector][j - 1])
                    break;
                place = j - 1;
            }
            /* Only the times move; the car index is written at the new place. */
            for (int i = race->sectorCounts[sector]; i > place; --i)
                race->sectorTimes[sector][i] = race->sectorTimes[sector][i - 1];
        }
        race->sectorTimes[sector][place] = time;
        race->sectorCars[sector][place] = index;
        ++race->sectorCounts[sector];
    }
}

extern "C" int processLapAndSplitCrossings(RaceSimulation *race, int index, int previous)
{
    CarState *car = &race->vehicles[index].state;
    int result = 0;
    int length = getCourseLengthFixed(race);
    int current = car->linePosition;

    /* A jump of more than half a lap crosses the start line. After a crossing in reverse
       LAP_BEFORE_START holds the splits back until it is undone. */
    if (previous <= current) {
        if (previous + length / 2 < current) {
            car->lapFlags |= LAP_BEFORE_START;
            result = 1;
        } else {
            int split = getSectorDistance(race, car->sector);
            if (!(car->lapFlags & LAP_BEFORE_START) && car->lap && previous < split &&
                current >= split) {
                if (!car->finished) {
                    unsigned int time =
                        (race->clock + (split - previous) * CLOCK_STEP / (current - previous)) / 3;
                    unsigned int elapsed = time - car->lapStartTime;
                    recordSectorCrossing(race, index, car->lap - 1, car->sector, time, elapsed);
                    recordSplitTime(race, index, car->lap - 1, car->sector, time, elapsed,
                                    car->penaltyFlags);
                }
                car->sector++;
            }
        }
    } else if (current + length / 2 < previous) {
        if (car->lapFlags & LAP_BEFORE_START) {
            car->lapFlags &= ~LAP_BEFORE_START;
        } else if (!car->lap && !race->rollingStart) {
            car->lap++;
        } else {
            int distance = length - previous;
            int span = distance + current;
            int delta = distance * CLOCK_STEP / span;
            int sector = car->sector;
            car->sector = 0;
            if (!car->finished) {
                unsigned int time = (race->clock + delta) / 3;
                unsigned int elapsed = time - car->lapStartTime;
                /* GT2 passed this 12-bit crossing fraction to finish timing.
                   Unused here, but the second division keeps span live in EE GCC. */
                int fraction = (distance << 12) / span;
                int lap = car->lap;
                car->lap++;
                if (lap) {
                    recordSectorCrossing(race, index, lap - 1, sector, time, elapsed);
                    handleLapCompletion(race, index, lap, time, elapsed, car->lapTopSpeed,
                                        car->penaltyFlags);
                    car->lapTopSpeed = car->displayedSpeed;
                    car->penaltyFlags = 0;
                    car->unused983 = 0;
                }
                car->lapStartTime = time;
            }
        }
    } else {
        result = 1;
    }
    return result;
}

/* The squares of 5 and 3 km/h. */
enum {
    WRONG_WAY_SPEED = 5 * KMH * (5 * KMH) >> 12,
    STOPPED_SPEED = 3 * KMH * (3 * KMH) >> 12
};

extern "C" void updateCarTrackProgress(RaceSimulation *race, int index)
{
    CoursePosition query;
    CarState *car = &race->vehicles[index].getState();
    int previous = car->linePosition;

    query.setFromCar(car->position[0], car->position[1], car->position[2]);
    query.setSection(car->courseSection);
    car->linePosition = (int)(race->course->getDistance(&query) * 65536.0f);
    if (processLapAndSplitCrossings(race, index, previous) == 1) {
        car->lapFlags |= LAP_BACKWARDS;
        int speedSquared = (int)(((long)car->speed * car->speed) >> 12) +
                           (int)(((long)car->lateralSpeed * car->lateralSpeed) >> 12);
        if (speedSquared > WRONG_WAY_SPEED) {
            if (!car->collisionFlags && car->controlMode != CONTROL_AI && !car->drivingMode)
                setVehicleWrongWayWarning(&race->vehicles[index], 1, 0);
        } else if (speedSquared < STOPPED_SPEED) {
            setVehicleWrongWayWarning(&race->vehicles[index], 0, 0);
        }
    } else {
        car->lapFlags &= ~LAP_BACKWARDS;
        setVehicleWrongWayWarning(&race->vehicles[index], 0, 0);
    }
}

extern "C" void updateRaceTrackProgress(RaceSimulation *race)
{
    for (int i = 0; i < race->vehicleCount; ++i)
        updateCarTrackProgress(race, race->order[i]);
}

unsigned int advanceRaceClock(RaceSimulation *race)
{
    return race->clock += CLOCK_STEP;
}
