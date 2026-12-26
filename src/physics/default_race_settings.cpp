/* The usual rules of a race. They are one RaceSettings record; the unit's empty exception
 * frame table follows.
 * Section: .data (0x0028F12C..0x0028F170, 68 bytes)
 */
#include "race_settings.h"

extern "C" {
RaceSettings g_defaultRaceSettings __attribute__((section(".data"))) = {
    80,                                 /* start speed in km/h */
    { 3, 0, 0 },
    { 101, 101, 101, 101 },             /* aiFrontGrips */
    { 99, 99, 99, 99 },                 /* aiRearGrips */
    { 99, 99, 99, 99 },                 /* aiSpeeds */
    { 100, 100, 100, 100 },             /* aiBraking */
    /* base percent, added speed, gap to the neighbour instead of the player, slowdown percent */
    100, 1, 1, 10,
    /* gaps where the slowdown starts and is full; boost percent, gap where the boost starts */
    10, 2, 10, 15,
    3,
    { 0, 0, 100 }
};
}
