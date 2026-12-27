#include "environment.h"

/* Converts g_environmentSettings byte tables into Q12/Q8 runtime physics globals. */
void loadEnvironmentSettings()
{
    int i;
    g_airDensity = (g_environmentSettings.airDensity << 12) / 10;
    if (g_environmentSettings.airDensity)
        g_slipstreamForceShare =
            (g_environmentSettings.slipstreamDensity << 12) / g_environmentSettings.airDensity;
    else
        g_slipstreamForceShare = 0;

    g_resistancePointCount = g_environmentSettings.resistancePointCount;
    for (i = 0; i < g_resistancePointCount; ++i) {
        g_resistanceSpeeds[i] = g_environmentSettings.resistanceSpeeds[i] * (2 * KMH);
        g_resistanceFactors[i] = (g_environmentSettings.resistanceFactors[i] << 12) / 1000;
    }
    g_resistanceCurve.count = g_resistancePointCount;
    g_resistanceCurve.x = g_resistanceSpeeds;
    g_resistanceCurve.y = g_resistanceFactors;

    for (i = 0; i < 8; ++i)
        g_surfaceResistanceScale[i] = (g_environmentSettings.resistanceScales[i] << 12) / 10;
    for (i = 0; i < 8; ++i)
        g_surfaceWaveAmplitude[i] = (g_environmentSettings.waveAmplitudes[i] << 12) / 1000;
    for (i = 0; i < 8; ++i)
        g_surfaceWaveFrequency[i] = (g_environmentSettings.waveFrequencies[i] << 8) / 10;
    for (i = 0; i < 8; ++i)
        g_surfaceWaveScaleFlags[i] = g_environmentSettings.waveScaleFlags[i];

    g_wallImpactFullSpeed = g_environmentSettings.wallFullSpeed * KMH;
    g_wallImpactFullSpeedAlternate = g_environmentSettings.wallFullSpeedAlternate * KMH;
    g_wallImpactSpeedRetention = (g_environmentSettings.wallSpeedRetention << 12) / 100;
    /* Volatile write preserves this store ahead of the epilogue return. */
    (volatile int &)g_wallImpactSpeedRetentionAlternate =
        (g_environmentSettings.wallSpeedRetentionAlternate << 12) / 100;
}

/* Fixed-point air density, rolling-resistance, surface-wave, and wall-impact globals. */
int g_airDensity = 0xccc;
int g_slipstreamForceShare = 0x400;
int g_resistancePointCount = 8;
unsigned char g_surfaceWaveScaleFlags[8] __attribute__((aligned(8))) = { 0, 0, 1, 1, 1, 1, 1, 1 };
int g_wallImpactFullSpeed = 0x21570;
int g_wallImpactFullSpeedAlternate = 0x10ab8;
int g_wallImpactSpeedRetention = 0x999;
int g_wallImpactSpeedRetentionAlternate = 0x4cc;

int g_resistanceSpeeds[8] __attribute__((aligned(8))) = {
    0, 4552, 22760, 66004, 132008, 227600, 350504, 455200
};
int g_resistanceFactors[8] = { 0, 0, 41, 61, 131, 295, 590, 1044 };
struct CurveInt g_resistanceCurve = { 8, g_resistanceSpeeds, g_resistanceFactors };
int g_surfaceResistanceScale[8] __attribute__((aligned(8))) = {
    409, 819, 52428, 104448, 6144, 4096, 52428, 409
};
short g_surfaceWaveAmplitude[8] = { 0, 0, 253, 512, 40, 20, 0, 0 };
short g_surfaceWaveFrequency[8] = { 512, 512, 2048, 5120, 5120, 2048, 1024, 512 };
struct EnvironmentSettings g_environmentSettings = {
    8, 2, 120, 60, 60, 30,
    { 0, 0, 0, 0, 0 },
    8,
    { 0, 2, 10, 29, 58, 100, 154, 200 },
    { 0, 0, 10, 15, 32, 72, 144, 255 },
    { 0, 0, 62, 50, 50, 5, 0, 0 },
    { 1, 2, 128, 255, 15, 10, 128, 1 },
    { 20, 20, 80, 200, 200, 80, 40, 20 },
    { 0, 0, 1, 1, 1, 1, 1, 1 }
};
