#ifndef CAR_SETUP_H
#define CAR_SETUP_H

#include "car_physics.h"
#include "car_spec.h"
#include "fixed_point.h"
#include "race_settings.h"

/* From the specification of a car to its parameters in the simulation. */

/* What an engine does over its speed, as the garage of the full game shows it. */
struct EnginePerformance {
    unsigned short peakPower, peakPowerRpm;     /* PS */
    unsigned short peakTorque, peakTorqueRpm;   /* tenths of a kgfm */
    unsigned short maximumRpm;
    short count;
    short rpms[16], powers[16], torques[16];
};

short calculateTireDimensions(const CarSpec *spec, int axle, short *radius, short *width,
                              short *height);
int resolveDrivetrainSettings(const CarSpec *spec, unsigned char *driveType,
                              unsigned char *drivenAxle, short *torqueSplit, short *couplingLimit);

void loadAiDriverSettings(AiDriverSettings *settings, int gripGroup);
void applyAiDriverSettings(AiDriverSettings *settings, int gripGroup, const RaceSettings *race);
void computeCarPeakGripForce(CarPhysics *physics, const AiDriverSettings *settings);

extern "C" {
void calculateGearRatios(CarSpec *spec, int topSpeed, short *ratios);
void buildEngineCurve(CarSpec *spec, EngineCurve *engine, int flags);
void computeDynoCurve(EngineCurve *engine, EnginePerformance *performance);
void buildTransmissionData(CarSpec *spec, CarTransmission *transmission, EngineCurve *engine,
                           int flags);
int buildCarPhysicsFromSpec(CarPhysics *physics, CarSpec *spec, int controlMode, int flags,
                            int options, const RaceSettings *race);
}

extern char g_differentialTypeCodes[8];    /* "frnmhvyt", by DifferentialType */
extern unsigned char g_springRateLow, g_springRateHigh;

#endif
