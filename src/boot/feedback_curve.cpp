#include "environment.h"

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
