/* Small data of the race units from the pause menu to camera_modes.cpp: texts of the pause
 * menu and the display, single values of the car physics and the names of the course lines.
 * Section: .sdata (0x002B2948..0x002B2A90, 328 bytes)
 */
#include "vtable.h"

struct RaceSmallData {
    struct PaddedHeaderStrings pauseMenuHeaderStrings[3];
    char emptyPauseLabel[8];
    char exitLabel[8];
    struct PaddedHeaderStrings raceHudHeaderStrings[5];
    char hudIntegerFormat[8];
    char hudSpeedUnitText[8];
    char hudSecondsText[8];
    int airDensity;                         /* Q12 */
    int slipstreamForceShare;               /* Q12 */
    int resistancePointCount;
    unsigned char surfaceWaveScaleFlags[8] __attribute__((aligned(8)));
    int wallImpactFullSpeed, wallImpactFullSpeedAlternate;              /* 120 and 60 km/h */
    int wallImpactSpeedRetention, wallImpactSpeedRetentionAlternate;    /* Q12 */
    unsigned char springRateLow, springRateHigh;
    char rightLineName[8] __attribute__((aligned(8)));
    char leftLineName[8];
    char pitInLineName[8];
    char pitStopLineName[8];
    char attackLineName[8];
    unsigned char courseLineInitializationOrder[7];
};

struct RaceSmallData g_raceSmallData __attribute__((section(".sdata"), aligned(8))) = {
    {
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS
    },
    "",
    "Exit",
    {
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS,
        PADDED_HEADER_STRINGS
    },
    "%d",
    "km/h",
    "sec.",
    0xccc,
    0x400,
    8,
    { 0, 0, 1, 1, 1, 1, 1, 1 },
    0x21570, 0x10ab8,
    0x999, 0x4cc,
    10, 192,
    "RIGHT",
    "LEFT",
    "PITIN",
    "PITSTOP",
    "ATTACK",
    { 6, 0, 1, 2, 5, 3, 4 }
};

__asm__(".globl g_emptyPauseLabel\ng_emptyPauseLabel = g_raceSmallData + 72\n");
__asm__(".globl g_exitLabel\ng_exitLabel = g_raceSmallData + 80\n");
__asm__(".globl g_hudIntegerFormat\ng_hudIntegerFormat = g_raceSmallData + 208\n");
__asm__(".globl g_hudSpeedUnitText\ng_hudSpeedUnitText = g_raceSmallData + 216\n");
__asm__(".globl g_hudSecondsText\ng_hudSecondsText = g_raceSmallData + 224\n");
__asm__(".globl g_airDensity\ng_airDensity = g_raceSmallData + 232\n");
__asm__(".globl g_slipstreamForceShare\ng_slipstreamForceShare = g_raceSmallData + 236\n");
__asm__(".globl g_resistancePointCount\ng_resistancePointCount = g_raceSmallData + 240\n");
__asm__(".globl g_surfaceWaveScaleFlags\ng_surfaceWaveScaleFlags = g_raceSmallData + 248\n");
__asm__(".globl g_wallImpactFullSpeed\ng_wallImpactFullSpeed = g_raceSmallData + 256\n");
__asm__(".globl g_wallImpactFullSpeedAlternate\ng_wallImpactFullSpeedAlternate = g_raceSmallData + 260\n");
__asm__(".globl g_wallImpactSpeedRetention\ng_wallImpactSpeedRetention = g_raceSmallData + 264\n");
__asm__(".globl g_wallImpactSpeedRetentionAlternate\ng_wallImpactSpeedRetentionAlternate = g_raceSmallData + 268\n");
__asm__(".globl g_springRateLow\ng_springRateLow = g_raceSmallData + 272\n");
__asm__(".globl g_springRateHigh\ng_springRateHigh = g_raceSmallData + 273\n");
__asm__(".globl g_rightLineName\ng_rightLineName = g_raceSmallData + 280\n");
__asm__(".globl g_leftLineName\ng_leftLineName = g_raceSmallData + 288\n");
__asm__(".globl g_pitInLineName\ng_pitInLineName = g_raceSmallData + 296\n");
__asm__(".globl g_pitStopLineName\ng_pitStopLineName = g_raceSmallData + 304\n");
__asm__(".globl g_attackLineName\ng_attackLineName = g_raceSmallData + 312\n");
__asm__(".globl g_courseLineInitializationOrder\ng_courseLineInitializationOrder = g_raceSmallData + 320\n");
