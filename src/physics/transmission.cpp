#include "car_setup.h"

/* The DifferentialType of a code letter. */
static inline char decodeDifferentialType(int letter)
{
    char code = letter;
    for (int i = 0; i < DIFFERENTIAL_TYPES; ++i) {
        if (g_differentialTypeCodes[i] == code) {
            code = i;
            break;
        }
    }
    return code;
}

/* Converts both axle differential code letters in CarSpec to DifferentialType indices. */
void decodeDifferentialTypeCodes(CarSpec *spec)
{
    for (int i = 0; i < sizeof(spec->differentials); ++i)
        spec->differentials[i] = decodeDifferentialType(spec->differentials[i]);
}

/* Converts both axle DifferentialType indices in CarSpec back to their code letters. */
void encodeDifferentialTypeCodes(CarSpec *spec)
{
    unsigned char *p = (unsigned char *)spec->differentials;
    for (int i = 0; i < sizeof(spec->differentials); ++i) {
        *p = *p >= DIFFERENTIAL_TYPES ? *p : ((unsigned char *)g_differentialTypeCodes)[*p];
        ++p;
    }
}

/* Recomputes spec->gearRatios for gearTopSpeed when gearsAdjustable is enabled. */
int tryRecalculateGearRatios(CarSpec *spec, int flags)
{
    if (!spec->gearsAdjustable)
        return 0;
    if (!spec->gearTopSpeed)
        return 0;
    int value;
    if (spec->gearTopSpeed == 255)
        value = 255;
    else
        value = spec->gearTopSpeed * 10;
    short *slots = spec->gearRatios;
    short empty = -1;
    for (int i = 7; i >= 0; --i)
        slots[i] = empty;
    calculateGearRatios(spec, value, slots);
    return 1;
}

/* Builds CarTransmission drivetrain layout, locks, ratios, inertias, and downshift RPMs. */
extern "C" void buildTransmissionData(CarSpec *spec, CarTransmission *transmission,
                                      EngineCurve *engine, int flags)
{
    int inertia[2], total[2];
    int i, j, peak;

    resolveDrivetrainSettings(spec, &transmission->driveType, &transmission->drivenAxle,
                              &transmission->torqueSplit, &transmission->couplingLimit);
    for (int axle = 0; axle < sizeof(transmission->differentials); ++axle)
        transmission->differentials[axle] = decodeDifferentialType(spec->differentials[axle]);

    switch (transmission->driveType) {
    case DRIVE_REAR:
        if (transmission->differentials[0])
            transmission->differentials[0] = DIFFERENTIAL_FREE;
        if (!transmission->differentials[1])
            transmission->differentials[1] = DIFFERENTIAL_NORMAL;
        break;
    case DRIVE_FRONT:
        if (!transmission->differentials[0])
            transmission->differentials[0] = DIFFERENTIAL_NORMAL;
        if (transmission->differentials[1])
            transmission->differentials[1] = DIFFERENTIAL_FREE;
        break;
    case DRIVE_FRONT_VISCOUS:
    case DRIVE_ALL:
    case DRIVE_REAR_CLUTCH:
    case DRIVE_REAR_CONTROLLED:
    case DRIVE_ALL_LOCKING:
        if (!transmission->differentials[0])
            transmission->differentials[0] = DIFFERENTIAL_NORMAL;
        if (!transmission->differentials[1])
            transmission->differentials[1] = DIFFERENTIAL_NORMAL;
        break;
    }

    for (int axle = 0; axle < sizeof(transmission->differentials); ++axle) {
        switch (transmission->differentials[axle]) {
        case DIFFERENTIAL_FREE:
        case DIFFERENTIAL_RIGID:
        case DIFFERENTIAL_NORMAL:
            transmission->preloads[axle] = 0;
            transmission->accelerationLocks[axle] = 0;
            transmission->decelerationLocks[axle] = 0;
            break;
        case DIFFERENTIAL_MECHANICAL:
        case DIFFERENTIAL_HELICAL:
            transmission->preloads[axle] = spec->preloads[axle] * KGF_SCALE / 4096;
            transmission->accelerationLocks[axle] = (spec->accelerationLocks[axle] << 12) / 100;
            transmission->decelerationLocks[axle] = (spec->decelerationLocks[axle] << 12) / 100;
            break;
        case DIFFERENTIAL_VISCOUS:
            transmission->preloads[axle] =
                fixedMulQ12(spec->preloads[axle] << 12, spec->preloads[axle] << 12);
            transmission->accelerationLocks[axle] =
                spec->accelerationLocks[axle] * KGF_SCALE / 40960;
            transmission->decelerationLocks[axle] = 0;
            break;
        case DIFFERENTIAL_YAW:
            transmission->preloads[axle] = spec->preloads[axle] * KGF_SCALE / 4096;
            transmission->accelerationLocks[axle] = (spec->accelerationLocks[axle] << 12) / 100;
            transmission->decelerationLocks[axle] = (spec->decelerationLocks[axle] << 12) / 100;
            break;
        case DIFFERENTIAL_TORQUE:
            transmission->preloads[axle] = (spec->preloads[axle] << 12) / 100;
            transmission->accelerationLocks[axle] = (spec->accelerationLocks[axle] << 12) / 100;
            transmission->decelerationLocks[axle] = (spec->decelerationLocks[axle] << 12) / 100;
            break;
        }
    }

    tryRecalculateGearRatios(spec, flags);
    transmission->gearCount = spec->gearCount;
    int count = transmission->gearCount;
    /* Two empty passes over the used and the unused gears */
    for (i = 0; i <= count; i++)
        ;
    for (i = 0; i <= transmission->gearCount; i++)
        transmission->ratios[i] =
            (long)spec->gearRatios[i] * ((long)spec->finalDriveRatio << 12) / 1000000;
    for (i = transmission->gearCount + 1; i < 8; i++)
        ;

    calculateTireDimensions(spec, 0, &transmission->tireRadii[0], &transmission->tireWidths[0],
                            &transmission->tireHeights[0]);
    calculateTireDimensions(spec, 1, &transmission->tireRadii[1], &transmission->tireWidths[1],
                            &transmission->tireHeights[1]);
    if (transmission->tireRadii[0])
        transmission->inverseTireRadii[0] = 0x1000000 / transmission->tireRadii[0];
    if (transmission->tireRadii[1])
        transmission->inverseTireRadii[1] = 0x1000000 / transmission->tireRadii[1];

    int front = spec->wheelInertia[0];
    int rear = spec->wheelInertia[1];
    inertia[0] = front;
    inertia[1] = rear;
    for (int axle = 0; axle < 2; axle++) {
        if (inertia[axle]) {
            transmission->wheelScales[axle] =
                fixedDivQ12(transmission->tireRadii[axle], inertia[axle] << 4);
            int inverse = transmission->inverseTireRadii[axle];
            transmission->wheelMasses[axle] =
                fixedMulQ12(inertia[axle], fixedMulQ12(inverse, inverse));
        }
    }
    if (spec->engineInertia) {
        transmission->engineInertia = (spec->engineInertia << 6) / 100;
        transmission->inverseEngineInertia =
            (INVERSE_TWO_PI * 100 << 12) / (spec->engineInertia << 2);
    }
    for (unsigned int axle = 0; axle < 2; axle++) {
        total[axle] = spec->shaftInertia[axle] << 4;
        total[axle] = total[axle] * spec->finalDriveRatio / 1000;
        total[axle] += inertia[axle] << 5;
        transmission->inertias[axle] = total[axle];
    }
    transmission->inverseInertia = fixedDivQ12(4096, total[0] + total[1]);

    peak = 0;
    transmission->idleRpm = spec->idleRpm * 10;
    transmission->redlineRpm = spec->redlineRpm * 100;
    for (int i = 0; i < engine->torque.count; ++i) {
        int value = interpolateIntCurve(&engine->torque, engine->speeds[i]);
        if (peak < value)
            peak = value;
    }
    transmission->engagementTorque = peak * 15 / 10;
    transmission->shiftTorque = spec->shiftTorque * KGF_SCALE / 4096;
    for (i = 0; i <= transmission->gearCount; i++)
        transmission->wheelRatios[i] =
            fixedDivQ12(transmission->ratios[i],
                        transmission->tireRadii[transmission->drivenAxle] * TWO_PI >> 12);

    if (transmission->gearCount == GEARS_VARIABLE)
        transmission->ratios[2] = (spec->gearRatios[2] << 12) / spec->gearRatios[1];
    if (transmission->gearCount == GEARS_VARIABLE)
        transmission->idleRpm = engine->minimumRpm;
    else if (transmission->idleRpm - 500 < engine->minimumRpm)
        transmission->idleRpm = engine->minimumRpm + 500;
    if (transmission->gearCount == GEARS_VARIABLE) {
        int i, peak = 0;
        j = engine->torque.count - 1;
        for (i = 0; i < engine->torque.count; i++) {
            if (peak < engine->torques[i]) {
                peak = engine->torques[i];
                j = i;
            }
        }
        transmission->downshiftRpms[0] = spec->torqueRpms[j] * 100;
    } else {
        for (i = 1; i < transmission->gearCount; ++i) {
            int speed, value;
            speed = RPM(transmission->redlineRpm);
            value = fixedMulQ12(speed,
                                fixedDivQ12(transmission->ratios[i + 1], transmission->ratios[i]));
            value = value * 60 / 4096;
            if (transmission->idleRpm + 1000 < value)
                transmission->downshiftRpms[i - 1] = value - 500;
            else
                transmission->downshiftRpms[i - 1] = transmission->idleRpm + 500;
        }
    }
}

/* Single-character differential type codes indexed by DifferentialType. */
char g_differentialTypeCodes[8] = { 'f', 'r', 'n', 'm', 'h', 'v', 'y', 't' };
