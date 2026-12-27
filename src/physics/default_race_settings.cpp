/* Default race rules record (rolling start speed, AI scaling, and rubber-banding). */
#include "race_settings.h"

extern "C" {
RaceSettings g_defaultRaceSettings __attribute__((section(".data"))) = {
    80,                                 /* start speed in km/h */
    { 3, 0, 0 },
    { 101, 101, 101, 101 },             /* aiFrontGrips */
    { 99, 99, 99, 99 },                 /* aiRearGrips */
    { 99, 99, 99, 99 },                 /* aiSpeeds */
    { 100, 100, 100, 100 },             /* aiBraking */
    /* basePercent, aiSpeedsAdd, scaleByNeighbour, slowdownPercent */
    100, 1, 1, 10,
    /* slowdownStart, slowdownFull, boostPercent, boostStart, boostFull */
    10, 2, 10, 15,
    3,
    { 0, 0, 100 }
};
}
