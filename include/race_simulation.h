#ifndef RACE_SIMULATION_H
#define RACE_SIMULATION_H

#include "car_state.h"

class RaceContext;
struct EnemyLines;

enum { RACE_CARS = 6, RACE_SECTORS = 4 };

enum {
    NO_LAP_TIME = 359999999,        /* 99:59:59.999 */
    CLOCK_SECOND = 3000,
    CLOCK_STEP = CLOCK_SECOND / FRAME_RATE
};

/* The rules of a race, taken from g_defaultRaceSettings. */
struct RaceSettings {
    unsigned char startSpeed;           /* km/h, 0 for a standing start */
    unsigned char unused1[3];
    /* The cars of the computer by their CarGripGroup, in percent, where 0 stands for 100. */
    unsigned char aiFrontGrips[4], aiRearGrips[4];
    unsigned char aiSpeeds[4], aiBraking[4];
    /* The time of a car runs faster or slower by its gap to the player. The gaps are in
       metres, and those of the full effect in tens of metres. */
    unsigned char basePercent;
    unsigned char aiSpeedsAdd;          /* to the speed as km/h beyond 100 */
    unsigned char scaleByNeighbour;     /* the gap to the next car instead */
    unsigned char slowdownPercent, slowdownStart, slowdownFull;
    unsigned char boostPercent, boostStart, boostFull;
    unsigned char unused29[35];
};

struct GapScale {
    int slowdown, slowdownStart, slowdownFull;
    int boost, boostStart, boostFull;
    int base;
};

/* Where a corner of one car is seen from another car, in the last two steps. */
enum CornerSide {
    CORNER_RIGHT = 1,
    CORNER_LEFT = 2,
    CORNER_BEHIND = 4,
    CORNER_AHEAD = 8,
    CORNER_FAR = 15
};

enum CarEdge { EDGE_NONE = -1, EDGE_FRONT, EDGE_REAR, EDGE_LEFT, EDGE_RIGHT };

struct CollisionCorner {
    unsigned char sides[2];
    unsigned char unused2[6];
    int x[2], y[2];
};

struct RaceSimulation {
    RaceSimulation() { enemyLines = 0; }

    RaceContext *context;
    int unused4[28];
    RaceSettings settings;
    GapScale gapScale;
    int unused208;
    RaceVehicle vehicles[RACE_CARS];
    int vehicleCount;
    int player;
    RaceCourse *course;
    EnemyLines *enemyLines;
    /* By the car and by the other cars without a gap for the car itself. */
    int cornerBank;                     /* which of the two steps is the current one */
    CollisionCorner corners[RACE_CARS][RACE_CARS][4];
    short hitFractions[RACE_CARS][RACE_CARS];   /* of the step, until the first contact */
    signed char hitCorners[RACE_CARS][RACE_CARS];       /* never read */
    signed char hitEdges[RACE_CARS][RACE_CARS];
    /* The cars that crossed the end of each sector on the newest lap, by time. */
    unsigned int sectorTimes[RACE_SECTORS][RACE_CARS];
    short sectorLaps[RACE_SECTORS];
    signed char sectorCounts[RACE_SECTORS], sectorFirsts[RACE_SECTORS];
    unsigned char sectorCars[RACE_SECTORS][RACE_CARS];  /* never read */
    unsigned int clock;
    unsigned char rollingStart;         /* the first lap counts from the line */
    unsigned char timeLimited;          /* to two hours */
    unsigned char unused21590[2];
    int order[RACE_CARS];               /* the cars by their position */
};

extern "C" {
/* race_step.cpp */
int getCourseLengthFixed(const RaceSimulation *race);    /* 16 fraction bits */
int getSectorDistance(const RaceSimulation *race, int sector);
void initializeSimulationSettings(RaceSimulation *race, int reset);
void initializeRaceSimulation(RaceSimulation *race, RaceContext *context);
void stepRaceSimulation(RaceSimulation *race);

/* race_gaps.cpp */
void configureGapTimeScaling(RaceSimulation *race, int enabled);
void applyPairCatchupScales(RaceSimulation *race, CarState *first, CarState *second);
void adjustTimeScaleForGap(RaceSimulation *race, CarState *neighbour, CarState *car);

/* race_order.cpp */
int getAdjustedLap(const CarState *car);
void getCarProgressDifference(const RaceSimulation *race, const CarState *a, const CarState *b,
                              int *laps, int *distance);
int compareCarProgress(const CarState *a, const CarState *b);
void updateRacePositions(RaceSimulation *race);
void initializeRacePositions(RaceSimulation *race);

/* race_timing.cpp */
void resetRaceTiming(RaceSimulation *race);
void updateRaceTrackProgress(RaceSimulation *race);

/* lap_time.cpp */
void formatLapTime(char *out, int time);    /* 12 characters and the end */
void recordSplitTime(RaceSimulation *race, int car, int lap, int sector,
                     unsigned int time, unsigned int elapsed, int penaltyFlags);
void handleLapCompletion(RaceSimulation *race, int car, int lap,
                         unsigned int time, unsigned int elapsed,
                         short topSpeed, int penaltyFlags);

/* collision_grid.cpp */
void initializeCollisionCache(RaceSimulation *race);
void invalidateCarCorners(RaceSimulation *race, int index);
void updateAllCollisionCorners(RaceSimulation *race);
void detectCarPairCollisions(RaceSimulation *race);
void resolveCarCollisionImpulses(RaceSimulation *race);
void refreshImpactedCarCorners(RaceSimulation *race);
void computeCarOverlapCorrections(RaceSimulation *race);

/* collision_step.cpp */
void updateCarCollisions(RaceSimulation *race);
}

unsigned int advanceRaceClock(RaceSimulation *race);

extern RaceSettings g_defaultRaceSettings;

#endif
