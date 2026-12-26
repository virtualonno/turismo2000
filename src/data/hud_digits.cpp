/* The usual rules of a race. They are one RaceSettings record; the unit's empty exception
 * frame table follows.
 * Section: .data (0x0028F12C..0x0028F170, 68 bytes)
 */
#include "race_simulation.h"

#define WORD __attribute__((section(".data")))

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

__asm__(".globl g_defaultAiFrontGrips\ng_defaultAiFrontGrips = g_defaultRaceSettings + 4\n");
__asm__(".globl g_defaultAiRearGrips\ng_defaultAiRearGrips = g_defaultRaceSettings + 8\n");
__asm__(".globl g_defaultAiSpeeds\ng_defaultAiSpeeds = g_defaultRaceSettings + 12\n");
__asm__(".globl g_defaultAiBraking\ng_defaultAiBraking = g_defaultRaceSettings + 16\n");
__asm__(".globl g_defaultCatchUpPercents\ng_defaultCatchUpPercents = g_defaultRaceSettings + 20\n");
__asm__(".globl g_defaultCatchUpGaps\ng_defaultCatchUpGaps = g_defaultRaceSettings + 24\n");
__asm__(".globl g_defaultFullBoostGap\ng_defaultFullBoostGap = g_defaultRaceSettings + 28\n");
__asm__(".globl g_defaultRaceSettingsUnused32\ng_defaultRaceSettingsUnused32 = g_defaultRaceSettings + 32\n");
__asm__(".globl g_defaultRaceSettingsUnused36\ng_defaultRaceSettingsUnused36 = g_defaultRaceSettings + 36\n");
__asm__(".globl g_defaultRaceSettingsUnused40\ng_defaultRaceSettingsUnused40 = g_defaultRaceSettings + 40\n");
__asm__(".globl g_defaultRaceSettingsUnused44\ng_defaultRaceSettingsUnused44 = g_defaultRaceSettings + 44\n");
__asm__(".globl g_defaultRaceSettingsUnused48\ng_defaultRaceSettingsUnused48 = g_defaultRaceSettings + 48\n");
__asm__(".globl g_defaultRaceSettingsUnused52\ng_defaultRaceSettingsUnused52 = g_defaultRaceSettings + 52\n");
__asm__(".globl g_defaultRaceSettingsUnused56\ng_defaultRaceSettingsUnused56 = g_defaultRaceSettings + 56\n");
__asm__(".globl g_defaultRaceSettingsUnused60\ng_defaultRaceSettingsUnused60 = g_defaultRaceSettings + 60\n");
