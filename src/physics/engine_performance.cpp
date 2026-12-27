#include "car_setup.h"

/* factor * x * x, each product rounded down. */
static inline int scaleSquare(int factor, int x)
{
    return (factor * ((x * x) >> 12)) >> 12;
}

/* Evaluates one turbo stage's Q12 boost contribution at rpm. */
extern "C" int computeTurboStageBoost(EngineCurve *engine, short rpm, int stage)
{
    int boost = 0;
    int peakRpm = engine->boostRpms[stage];

    if (rpm < peakRpm) {
        switch (engine->boostModes[stage]) {
        case BOOST_FALLING:
            boost = engine->boostPeaks[stage] -
                    scaleSquare(engine->boostFalloffs[stage], rpm - peakRpm);
            break;
        case BOOST_RISING:
            boost = scaleSquare(engine->boostFalloffs[stage], rpm);
            break;
        case BOOST_LINEAR:
            boost = engine->boostPeaks[stage] * rpm / peakRpm;
            break;
        }
    } else if (rpm < peakRpm * 3) {
        boost = engine->boostPeaks[stage] -
                scaleSquare(engine->boostFalloffs[stage] / 4, rpm - peakRpm);
    }
    return boost;
}

/* Sums active turbo stage boosts for both turbine speeds onto unity (4096). */
extern "C" int sumTurboBoost(EngineCurve *engine, short firstRpm, short secondRpm)
{
    short speeds[2];
    int boost = 0;
    speeds[0] = firstRpm;
    speeds[1] = secondRpm;
    for (int stage = 0; stage < 2; ++stage) {
        if (engine->boostPeaks[stage] != 0)
            boost += computeTurboStageBoost(engine, speeds[stage], stage);
    }
    return boost + 4096;
}

/* Evaluates combined turbo boost clamped to engine->boostLimit + 4096. */
extern "C" int evaluateTurboBoostClamped(EngineCurve *engine, short firstRpm, short secondRpm)
{
    int boost = sumTurboBoost(engine, firstRpm, secondRpm);
    int limit = engine->boostLimit + 4096;

    if (limit < boost) {
        boost = limit;
    }
    return boost;
}

/* Populates Q12 turbo stage curves and falloff factors from CarSpec boost fields. */
void initTurboCurve(CarSpec *spec, EngineCurve *engine, int flags)
{
    if (spec->boostLimit == 0) {
        engine->boostLimit = 0;
    } else {
        engine->boostLimit = (spec->boostLimit * 4096) / 10;
        if (spec->turbos[0].rpm == 0 || spec->turbos[0].peak == 0 ||
            spec->turbos[0].response == 0) {
            engine->boostLimit = 0;
        }
    }

    if (engine->boostLimit == 0) {
        engine->boostModes[0] = BOOST_FALLING;
        engine->boostPeaks[0] = 0;
        engine->boostResponses[0] = 0;
        engine->boostFalloffs[0] = 0;
        engine->boostRpms[0] = 0;
        engine->boostModes[1] = BOOST_FALLING;
        engine->boostPeaks[1] = 0;
        engine->boostResponses[1] = 0;
        engine->boostFalloffs[1] = 0;
        engine->boostRpms[1] = 0;
        return;
    }

    engine->boostModes[0] = spec->boostModes[0];
    if (engine->boostModes[0] > BOOST_LINEAR) {
        engine->boostModes[0] = BOOST_FALLING;
    }
    engine->boostPeaks[0] = (spec->turbos[0].peak * 4096) / 10;
    engine->boostResponses[0] = (spec->turbos[0].response * 4096) / 10;
    int center = spec->turbos[0].rpm * 100;
    unsigned int square = center * center;
    engine->boostRpms[0] = center;
    engine->boostFalloffs[0] = fixedDivQ12(engine->boostPeaks[0], square >> 12);

    engine->boostModes[1] = BOOST_FALLING;
    engine->boostPeaks[1] = 0;
    engine->boostResponses[1] = 0;
    engine->boostRpms[1] = 0;
    engine->boostFalloffs[1] = 0;

    if ((spec->turbos[1].peak + spec->turbos[1].response + spec->turbos[1].rpm) != 0 &&
        spec->turbos[1].peak != 0 && spec->turbos[1].rpm != 0 && spec->turbos[1].response != 0) {
        engine->boostModes[1] = spec->boostModes[1];
        if (engine->boostModes[1] > BOOST_LINEAR) {
            engine->boostModes[1] = BOOST_FALLING;
        }
        engine->boostPeaks[1] = (spec->turbos[1].peak * 4096) / 10;
        engine->boostResponses[1] = (spec->turbos[1].response * 4096) / 10;
        int center = spec->turbos[1].rpm * 100;
        unsigned int square = center * center;
        engine->boostRpms[1] = center;
        engine->boostFalloffs[1] = fixedDivQ12(engine->boostPeaks[1], square >> 12);
    }
}

/* Builds the Q12 RPM-vs-torque curve, engine-brake slope, and boost-clamped torques from CarSpec. */
extern "C" void buildEngineCurve(CarSpec *spec, EngineCurve *engine, int flags)
{
    int i;
    int lowScale, highScale;

    engine->minimumRpm = spec->minimumRpm * 10;
    if (spec->maximumRpm)
        engine->maximumRpm = spec->maximumRpm * 100;
    else
        engine->maximumRpm = spec->torqueRpms[spec->torquePointCount - 1] * 100;
    if (engine->maximumRpm < spec->redlineRpm * 100 + 500)
        engine->maximumRpm = spec->redlineRpm * 100 + 500;
    if (spec->torques[spec->torquePointCount - 1] == 0)
        spec->torques[spec->torquePointCount - 1] = spec->torques[spec->torquePointCount - 2];

    lowScale = spec->lowTorqueScale;
    if (lowScale == 0)
        lowScale = 100;
    lowScale *= 10;
    highScale = spec->highTorqueScale;
    if (highScale == 0)
        highScale = 1000;

    int points = spec->torquePointCount;
    int lowRpm = spec->torqueRpms[0];
    int highRpm = spec->torqueRpms[points - 1];
    for (i = 0; i < points; ++i) {
        int mult, rpm, interp, scale;
        mult = spec->torqueScale;
        if (mult == 0)
            mult = 1000;
        if (mult < 256)
            mult *= 10;
        rpm = spec->torqueRpms[i];
        interp = (highScale - lowScale) * (rpm - lowRpm) / (highRpm - lowRpm);
        engine->speeds[i] = rpm * (100 << 12) / 60;
        scale = mult * (lowScale + interp);
        engine->torques[i] =
            ((long long)((spec->torques[i] * KGF_SCALE) / 4096) * scale) / 100000000;
    }

    engine->torque.count = spec->torquePointCount;
    engine->torque.x = engine->speeds;
    engine->torque.y = engine->torques;

    engine->brakeSlope = fixedDivQ12((spec->engineBrakeTorque * KGF_SCALE) / 4096,
                                     engine->speeds[spec->torquePointCount - 1]);

    initTurboCurve(spec, engine, flags);

    for (i = 0; i < engine->torque.count; ++i) {
        short rpm;
        int clamped, boost, ratio;
        rpm = spec->torqueRpms[i] * 100;
        clamped = evaluateTurboBoostClamped(engine, rpm, rpm);
        boost = sumTurboBoost(engine, rpm, rpm);
        ratio = fixedDivQ12(clamped, boost);
        engine->torques[i] = fixedMulQ12(ratio, engine->torques[i]);
    }
}

/* Samples EngineCurve every 100 RPM to populate dyno power/torque tables and peak figures. */
extern "C" void computeDynoCurve(EngineCurve *engine, EnginePerformance *performance)
{
    int powerMax = 0, powerRpm = 0, torqueMax = 0, torqueRpm = 0;
    int count = 0;
    int i, rpm, limit;

    for (i = 0; i < engine->torque.count; ++i) {
        rpm = engine->speeds[i] * 60 / 4096;
        rpm = (rpm + 50) / 100 * 100;
        if (count <= 0 || performance->rpms[count - 1] < rpm)
            performance->rpms[count++] = rpm;
    }
    performance->count = count;
    limit = performance->maximumRpm = engine->maximumRpm;
    if (limit < performance->rpms[count - 1])
        limit = performance->rpms[count - 1];
    i = 0;
    for (rpm = performance->rpms[0]; rpm <= limit; rpm += 100) {
        int value = interpolateIntCurve(&engine->torque, rpm * 4096 / 60);
        int torque = value * 10 / 39;
        /* PS is the product of kgfm and turns per minute by 716; the thousand between the
           units counts as 1024 here. */
        int power = fixedDivQ12(fixedMulQ12(fixedDivQ12(value, GRAVITY), rpm), 2864);
        if (performance->rpms[i] == rpm) {
            performance->powers[i] = power;
            performance->torques[i] = torque;
            ++i;
        }
        if (rpm <= performance->maximumRpm) {
            if (torqueMax < torque) {
                torqueMax = torque;
                torqueRpm = rpm;
            }
            if (powerMax < power) {
                powerMax = power;
                powerRpm = rpm;
            }
        }
    }
    if (performance) {
        performance->peakPower = powerMax;
        performance->peakPowerRpm = powerRpm;
        performance->peakTorque = torqueMax;
        performance->peakTorqueRpm = torqueRpm;
    }
}

/* Builds a temporary EngineCurve, computes its dyno curve, and returns peak power in PS. */
extern "C" int computePeakPower(CarSpec *spec, EnginePerformance *performance)
{
    EngineCurve engine;
    buildEngineCurve(spec, &engine, 0);
    computeDynoCurve(&engine, performance);
    return performance->peakPower;
}
