#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "fixed_point.h"

/* The air, the ground and the walls as every car meets them, made from
   g_environmentSettings. Numbers have 12 fraction bits unless noted, and the arrays of
   eight go by WheelSurface. */

struct EnvironmentSettings {
    unsigned char airDensity, slipstreamDensity;            /* tenths */
    unsigned char wallFullSpeed, wallSpeedRetention;        /* km/h and percent */
    unsigned char wallFullSpeedAlternate, wallSpeedRetentionAlternate;
    unsigned char unused6[5];
    unsigned char resistancePointCount;
    unsigned char resistanceSpeeds[8];                      /* 2 km/h */
    unsigned char resistanceFactors[8];                     /* thousandths */
    unsigned char waveAmplitudes[8];                        /* thousandths */
    unsigned char resistanceScales[8];                      /* tenths */
    unsigned char waveFrequencies[8];                       /* tenths */
    unsigned char waveScaleFlags[8];
};

extern struct EnvironmentSettings g_environmentSettings;

extern int g_airDensity;
extern int g_slipstreamForceShare;      /* of the air, left in a full slipstream */

/* The rolling resistance of a car by its speed and by the ground. */
extern int g_resistancePointCount;
extern int g_resistanceSpeeds[8], g_resistanceFactors[8];
extern struct CurveInt g_resistanceCurve;
extern int g_surfaceResistanceScale[8];

/* The waves of the ground under a wheel. */
extern short g_surfaceWaveAmplitude[8];
extern short g_surfaceWaveFrequency[8];             /* 8 fraction bits */
extern unsigned char g_surfaceWaveScaleFlags[8];    /* the waves grow with the speed */

/* A car keeps this share of its speed when it hits a wall at full speed or more. */
extern int g_wallImpactFullSpeed, g_wallImpactSpeedRetention;
extern int g_wallImpactFullSpeedAlternate, g_wallImpactSpeedRetentionAlternate;     /* unused */

#endif
