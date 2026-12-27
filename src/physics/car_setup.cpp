#include "car_setup.h"
#include "car_simulation.h"
#include "environment.h"

/* Multiply signed Q12 values, truncating the result toward zero. */
int fixedMulQ12(int a, int b)
{
    long product = (long)a * b;
    int whole = product >> 12;
    int fraction = product & 4095;
    int bias = a ^ b;
    bias = (bias >> 31) & 4095;
    return whole + ((fraction + bias) >> 12);
}

int fixedMulQ12Shift(int a, int b, int shift)
{
    long product = (long)a * b;
    shift += 12;
    int mask = (1 << shift) - 1;
    int bias = ((a ^ b) >> 31) & mask;
    return (int)(product >> shift) + ((((int)product & mask) + bias) >> shift);
}

int fixedDivQ12(int a, int b)
{
    return ((long)a << 12) / b;
}

int fixedDivQ12Shift(int a, int b, int shift)
{
    return ((long)a << (12 + shift)) / b;
}

int fixedSumProductsQ12(int a, int b, int c, int d)
{
    long sum = (long)a * b + (long)c * d;
    if (sum < 0)
        sum += 4095;
    return sum >> 12;
}

int fixedSumProductsQ12Shift(int a, int b, int c, int d, int shift)
{
    long sum = (long)a * b + (long)c * d;
    if (sum < 0)
        sum += (1 << (12 + shift)) - 1;
    return sum >> (12 + shift);
}

void estimateCarTopSpeed(CarPhysics *physics)
{
    CarTransmission *transmission = &physics->transmission;
    if (transmission->gearCount == GEARS_REGULATED) {
        physics->topSpeed = 180 * KMH;
        return;
    }
    int limit = ((long)physics->topSpeed * 14745) >> 24;    /* km/h */
    int step = limit / 500 + 1;
    int gear = 1;
    for (int kph = 0; kph < limit; kph += step) {
        int speed = kph * KMH;
        int engineSpeed = fixedMulQ12(speed, transmission->wheelRatios[gear]);
        int rpm = engineSpeed * 60 / 4096;
        int torque = interpolateIntCurve(&physics->engine.torque, engineSpeed);
        int drive = fixedMulQ12(torque, fixedMulQ12(TWO_PI, transmission->wheelRatios[gear]));
        int pressure = computeDynamicPressure(speed);
        int frontDownforce = computeDownforce(physics->downforceAreas[0], pressure);
        int rearDownforce = computeDownforce(physics->downforceAreas[1], pressure);
        int factor = interpolateIntCurve(&g_resistanceCurve, speed);
        int scale = fixedMulQ12(g_surfaceResistanceScale[SURFACE_ROAD], factor);
        int resistance = fixedMulQ12(physics->weight + frontDownforce + rearDownforce, scale);
        resistance += computeDragForce(physics->dragArea, pressure);
        if (resistance < drive)
            physics->topSpeed = speed;
        if (gear < transmission->gearCount && rpm > transmission->redlineRpm)
            ++gear;
    }
}

/* A car below 900 kg gets heavier; one of 750 kg or less counts 810. The test for 400 can't
   hold. */
short adjustLowCarMass(short value)
{
    if (value >= 900)
        return value;
    if (value < 750)
        value = 750;
    if (value <= 400)
        return 600;
    return 600 + (value - 400) * 300 / 500;
}

int clampYawInertia(int value)
{
    if (value < 12000)
        value = 12000;
    return value;
}

int clampRollInertia(int value)
{
    if (value < 12000)
        value = 12000;
    return value;
}

void finalizeCarSpeedParameters(CarPhysics *physics, int flags)
{
    int engineSpeed = RPM(physics->engine.maximumRpm);
    physics->topSpeed = fixedDivQ12(
        engineSpeed, physics->transmission.wheelRatios[physics->transmission.gearCount]);
    int mass = physics->mass;
    int front = fixedMulQ12(physics->brakeTorques[0], physics->transmission.inverseTireRadii[0]);
    int rear = fixedMulQ12(physics->brakeTorques[1], physics->transmission.inverseTireRadii[1]);
    physics->brakingDistanceScale = fixedDivQ12(mass, (front + rear) << 2);
    estimateCarTopSpeed(physics);
}

void setCarSetupOptions(CarPhysics *physics, int options)
{
    physics->options = options;
}

/* The curve through the origin and two points. They have to lie between a line and a square
   root, otherwise all stays 0. */
void fitDamperCurve(int *offset, int *base, int *scale, short x0, int y0, short x1, int y1,
                    int flags, const char *label)
{
    *offset = *base = *scale = 0;
    if (!y0 || !y1 || !x0 || !x1 || x0 >= x1 || y0 >= y1)
        return;

    int det = fixedMulQ12(y0, x1) - fixedMulQ12(y1, x0);
    if (det <= 0)
        return;
    int diff = fixedMulQ12(fixedMulQ12(y0, y0), x1) - fixedMulQ12(fixedMulQ12(y1, y1), x0);
    if (diff > 0)
        return;

    int square = fixedDivQ12(fixedMulQ12(fixedMulQ12(y0, y1), y1 - y0), det);
    int half = fixedDivQ12(diff, 2 * det);
    *scale = (int)(sqrtf(square / 4096.0f) * 4096.0f);
    int shift = fixedDivQ12(fixedMulQ12(half, half), square);
    *offset = -shift;
    *base = fixedMulQ12(-*scale, (int)(sqrtf(shift / 4096.0f) * 4096.0f));
}

/* In tenths of kgf/mm. */
int interpolateSpringRate(int stiffness)
{
    int low = g_springRateLow;
    return low + (stiffness - 10) * (g_springRateHigh - low) / 245;
}

void initializeAxleSuspension(CarSuspension *suspension, const CarSpecSuspension *spec,
                              unsigned char damperPercent, int flags)
{
    suspension->springRate = interpolateSpringRate(spec->springRate) * KGF(100);
    int scale = (100 << 12) / damperPercent;
    short x0 = (spec->bound[0] << 12) / 100;
    short x1 = (spec->bound[2] << 12) / 100;
    int y0 = spec->bound[1] * (5 * KGF_SCALE) / 4096;
    int y1 = spec->bound[3] * (5 * KGF_SCALE) / 4096;
    x0 = fixedMulQ12(scale, x0);
    x1 = fixedMulQ12(scale, x1);
    fitDamperCurve(&suspension->bound.offset, &suspension->bound.base, &suspension->bound.scale,
                   x0, y0, x1, y1, flags, "Front/Bound");
    x0 = (spec->rebound[0] << 12) / 100;
    x1 = (spec->rebound[2] << 12) / 100;
    y0 = spec->rebound[1] * (5 * KGF_SCALE) / 4096;
    y1 = spec->rebound[3] * (5 * KGF_SCALE) / 4096;
    x0 = fixedMulQ12(scale, x0);
    x1 = fixedMulQ12(scale, x1);
    fitDamperCurve(&suspension->rebound.offset, &suspension->rebound.base,
                   &suspension->rebound.scale, x0, y0, x1, y1, flags, "Front/Rebound");
    suspension->antiRoll = spec->antiRoll * (10 * KGF_SCALE) / 4096;
    suspension->bumpRate = spec->bumpRate * (100 * KGF_SCALE) / 4096;
    suspension->unsprungMass = spec->unsprungMass;
    suspension->unsprungWeight = spec->unsprungMass * KGF_SCALE / 16384;
}

void computeSuspensionTravelLimits(CarPhysics *physics, CarSuspension *suspension,
                                   const CarSpec *spec, int axle, int flags)
{
    if (suspension->springRate) {
        suspension->restLength =
            -fixedDivQ12(physics->sprungWeights[axle] / 2, suspension->springRate);
    }
    suspension->rideOffset = suspension->restLength +
                             (physics->transmission.tireRadii[axle] - physics->axleHeights[axle]);
    suspension->minimumLength = suspension->rideOffset - physics->transmission.tireRadii[axle];
    int travel = (spec->bumpTravels[axle] << 12) / 1000;
    if (physics->axleHeights[axle] < travel)
        travel = physics->axleHeights[axle];
    suspension->bumpStart = suspension->minimumLength + travel;
    suspension->minimumLength = suspension->bumpStart;
    suspension->maximumLength =
        suspension->minimumLength +
        (physics->axleHeights[axle] + (spec->reboundTravels[axle] << 12) / 1000);
    /* Beyond this the wheel hangs on the spring. */
    int limit = fixedDivQ12(suspension->unsprungWeight, suspension->springRate);
    if (suspension->maximumLength > limit)
        suspension->maximumLength = limit;
}

/* After the record was copied its curves still point into the old one. */
void rebindCarCurvePointers(CarPhysics *physics)
{
    EngineCurve *engine = &physics->engine;
    engine->torque.x = engine->speeds;
    engine->torque.y = engine->torques;
    physics->steeringCurve.x = physics->steeringSpeeds;
    physics->steeringCurve.y = physics->steeringAngles;
    for (int i = 0; i < 2; ++i) {
        CarTire *tire = &physics->tires[i];
        tire->slipAngleCurve.x = tire->slipAngles;
        tire->slipAngleCurve.y = tire->slipAngleForces;
        tire->longitudinalCurve.x = tire->slips;
        TireSlipForces *forces = &tire->slipForces;
        tire->longitudinalCurve.y = forces->longitudinal;
        forces->lateralCurve.x = tire->slips;
        forces->lateralCurve.y = forces->lateral;
        tire->loadCurve.x = tire->loads;
        tire->loadCurve.y = tire->loadForces;
        tire->camberCurve.x = tire->camberAngles;
        tire->camberCurve.y = tire->camberFactors;
    }
}

/* Joins the curves of a driven and of a braked wheel at the point without slip. */
void buildTireSlipGripCurves(unsigned char *drivingSlips, unsigned char *drivingGrips,
                             unsigned char *drivingLateralGrips, int drivingCount,
                             unsigned char *brakingSlips, unsigned char *brakingGrips,
                             unsigned char *brakingLateralGrips, int brakingCount,
                             CarTire *tire)
{
    drivingSlips[0] = 0;
    drivingGrips[0] = 0;
    brakingSlips[0] = 0;
    brakingGrips[0] = 0;
    drivingLateralGrips[0] = brakingLateralGrips[0];
    int i, j;
    int peak = 0;
    /* Driving slips occupy the negative side; braking slips share the zero sample. */
    tire->slipForces.drivingPeak = 0;
    for (i = 0; i < drivingCount; ++i) {
        j = drivingCount - 1 - i;
        tire->slips[j] = (-drivingSlips[i] * 4096) / 255;
        tire->slipForces.longitudinal[j] = (drivingGrips[i] << 12) / 200;
        if (tire->slipForces.longitudinal[j] > peak) {
            peak = tire->slipForces.longitudinal[j];
            tire->slipForces.drivingPeak = tire->slips[j];
        }
        tire->slipForces.lateral[j] = (drivingLateralGrips[i] << 12) / 200;
    }
    peak = 0;
    tire->slipForces.brakingPeak = 0;
    for (i = 0; i < brakingCount; ++i) {
        j = drivingCount + i - 1;
        tire->slips[j] = (brakingSlips[i] << 12) / 255;
        tire->slipForces.longitudinal[j] = (brakingGrips[i] << 12) / 200;
        if (tire->slipForces.longitudinal[j] > peak) {
            peak = tire->slipForces.longitudinal[j];
            tire->slipForces.brakingPeak = tire->slips[j];
        }
        tire->slipForces.lateral[j] = (brakingLateralGrips[i] << 12) / 200;
    }
    tire->longitudinalCurve.count = drivingCount + brakingCount - 1;
    tire->longitudinalCurve.x = tire->slips;
    tire->longitudinalCurve.y = tire->slipForces.longitudinal;
    tire->slipForces.lateralCurve.count = drivingCount + brakingCount - 1;
    tire->slipForces.lateralCurve.x = tire->slips;
    tire->slipForces.lateralCurve.y = tire->slipForces.lateral;
}

void buildTireGripCurve(unsigned char *angles, unsigned char *grips, unsigned char count,
                        CarTire *tire, int flags)
{
    angles[0] = 0;
    grips[0] = 0;
    for (int i = 0; i < count; ++i) {
        tire->slipAngles[i] = (angles[i] << 10) / 255;
        tire->slipAngleForces[i] = (grips[i] << 12) / 200;
    }
    tire->slipAngleCurve.count = count;
    tire->slipAngleCurve.x = tire->slipAngles;
    tire->slipAngleCurve.y = tire->slipAngleForces;
}

void buildTireLoadCamberCurves(unsigned char *loads, unsigned char *loadGrips,
                               unsigned char loadCount, unsigned char *angles,
                               unsigned char *angleGrips, unsigned char angleCount,
                               short width, int gripScale, CarTire *tire, int flags)
{
    int i;

    tire->gripScale = gripScale;
    loads[0] = 0;
    for (i = 0; i < loadCount; ++i) {
        int load = (width * (loads[i] * (20 * KGF_SCALE) / 4096)) >> 12;
        tire->loads[i] = load;
        tire->loadForces[i] = fixedMulQ12(gripScale, load) * loadGrips[i] / 200;
    }
    tire->loadCurve.count = loadCount;
    tire->loadCurve.x = tire->loads;
    tire->loadCurve.y = tire->loadForces;

    angles[0] = 0;
    for (i = 0; i < angleCount; ++i) {
        tire->camberAngles[i] = angles[i] * DEGREES(20) / 255;
        tire->camberFactors[i] = (angleGrips[i] << 12) / 200;
    }
    tire->camberCurve.count = angleCount;
    tire->camberCurve.x = tire->camberAngles;
    tire->camberCurve.y = tire->camberFactors;
}

int getCarGripGroup(int driveType)
{
    int group = GRIP_REAR_DRIVE;
    switch (driveType) {
    case DRIVE_FRONT:
    case DRIVE_FRONT_VISCOUS:
        group = GRIP_FRONT_DRIVE;
        break;
    case DRIVE_ALL:
    case DRIVE_REAR_CLUTCH:
    case DRIVE_ALL_LOCKING:
        group = GRIP_ALL_DRIVE;
        break;
    case DRIVE_REAR_CONTROLLED:
        group = GRIP_CONTROLLED_DRIVE;
        break;
    }
    return group;
}

extern "C" int buildCarPhysicsFromSpec(CarPhysics *physics, CarSpec *spec, int controlMode,
                                       int flags, int options, const RaceSettings *race)
{
    int axleGrips[2], gripPercents[2];

    setCarSetupOptions(physics, options);
    if (spec->driveLayout > LAYOUT_REAR_ENGINE)
        spec->driveLayout = LAYOUT_FRONT_ENGINE;

    int frontPercent = spec->frontWeight;
    physics->frontExtent = (spec->frontExtent << 12) / 1000;
    physics->rearExtent = (spec->rearExtent << 12) / 1000;
    physics->wheelbase = (spec->wheelbase << 12) / 1000;
    physics->axleDistances[1] = physics->wheelbase * frontPercent / 100;
    physics->axleDistances[0] = physics->wheelbase - physics->axleDistances[1];
    physics->frontWeight = (frontPercent << 12) / 100;
    physics->rearWeight = 4096 - physics->frontWeight;
    physics->centerOffset = (physics->axleDistances[1] - physics->axleDistances[0]) / 2;
    physics->frontExtent -= physics->centerOffset;
    physics->rearExtent += physics->centerOffset;
    physics->width = (spec->width << 12) / 1000;
    physics->halfTracks[0] = (spec->tracks[0] << 12) / 2000;
    physics->halfTracks[1] = (spec->tracks[1] << 12) / 2000;
    physics->track = physics->halfTracks[0] * frontPercent / 50 +
                     physics->halfTracks[1] * (100 - frontPercent) / 50;
    physics->height = (spec->height << 12) / 1000;
    physics->width -= physics->width / 20;

    buildEngineCurve(spec, &physics->engine, flags);
    buildTransmissionData(spec, &physics->transmission, &physics->engine, flags);
    physics->gripGroup = getCarGripGroup(physics->transmission.driveType);

    buildTireSlipGripCurves(
        spec->slipRatioCurves[0][0].slips, spec->slipRatioCurves[0][0].longitudinalGrips,
        spec->slipRatioCurves[0][0].lateralGrips, spec->slipRatioCurves[0][0].count,
        spec->slipRatioCurves[0][1].slips, spec->slipRatioCurves[0][1].longitudinalGrips,
        spec->slipRatioCurves[0][1].lateralGrips, spec->slipRatioCurves[0][1].count,
        &physics->tires[0]);
    buildTireSlipGripCurves(
        spec->slipRatioCurves[1][0].slips, spec->slipRatioCurves[1][0].longitudinalGrips,
        spec->slipRatioCurves[1][0].lateralGrips, spec->slipRatioCurves[1][0].count,
        spec->slipRatioCurves[1][1].slips, spec->slipRatioCurves[1][1].longitudinalGrips,
        spec->slipRatioCurves[1][1].lateralGrips, spec->slipRatioCurves[1][1].count,
        &physics->tires[1]);

    buildTireGripCurve(spec->slipAngleCurves[0].angles, spec->slipAngleCurves[0].grips,
                       spec->slipAngleCurves[0].count, &physics->tires[0], flags);
    buildTireGripCurve(spec->slipAngleCurves[1].angles, spec->slipAngleCurves[1].grips,
                       spec->slipAngleCurves[1].count, &physics->tires[1], flags);

    physics->peakSlipAngle = findPeakFrontLateralForceAngle(physics);
    if (physics->peakSlipAngle > DEGREES(30))
        physics->peakSlipAngle = DEGREES(30);

    for (int surface = 0; surface < 8; ++surface) {
        int percent = spec->surfaceGrips[surface];
        if (percent == 0) {
            physics->surfaceGrips[surface] = 256;
            physics->inverseSurfaceGrips[surface] = 256;
        } else {
            physics->surfaceGrips[surface] = (percent << 8) / 100;
            physics->inverseSurfaceGrips[surface] = (100 << 8) / percent;
        }
    }

    int axle;
    axleGrips[0] = spec->tireGrips[0];
    axleGrips[1] = spec->tireGrips[1];
    for (axle = 0; axle < 2; ++axle) {
        if (axleGrips[axle] == 0)
            axleGrips[axle] = 100;
    }

    /* A tire with more grip wears faster. */
    for (axle = 0; axle < 2; ++axle) {
        int wear;
        if (axleGrips[axle] < 175)
            wear = ((axleGrips[axle] - 175) << 12) / 100 + 4096;
        else
            wear = ((axleGrips[axle] - 175) << 12) / 50 + 4096;
        if (wear < 512)
            wear = 512;
        physics->lateralWear[axle] = wear * 8 / 100;
        physics->slipWear[axle] = wear * 35 / 100;
    }

    for (axle = 0; axle < 2; ++axle)
        axleGrips[axle] = (axleGrips[axle] << 12) / 100;

    gripPercents[0] = spec->gripPercents[0];
    gripPercents[1] = spec->gripPercents[1];
    for (axle = 0; axle < 2; ++axle) {
        if (gripPercents[axle] == 0)
            gripPercents[axle] = 100;
        axleGrips[axle] = gripPercents[axle] * axleGrips[axle] / 100;
    }

    if (controlMode == CONTROL_AI) {
        int group = physics->gripGroup;
        gripPercents[0] = race->aiFrontGrips[group];
        gripPercents[1] = race->aiRearGrips[group];
        for (axle = 0; axle < 2; ++axle) {
            if (gripPercents[axle] == 0)
                gripPercents[axle] = 100;
            axleGrips[axle] = gripPercents[axle] * axleGrips[axle] / 100;
        }
    }

    buildTireLoadCamberCurves(
        spec->loadCurves[0].inputs, spec->loadCurves[0].grips, spec->loadCurves[0].count,
        spec->camberCurves[0].inputs, spec->camberCurves[0].grips, spec->camberCurves[0].count,
        physics->transmission.tireWidths[0], axleGrips[0], &physics->tires[0], flags);
    buildTireLoadCamberCurves(
        spec->loadCurves[1].inputs, spec->loadCurves[1].grips, spec->loadCurves[1].count,
        spec->camberCurves[1].inputs, spec->camberCurves[1].grips, spec->camberCurves[1].count,
        physics->transmission.tireWidths[1], axleGrips[1], &physics->tires[1], flags);

    /* Drag and downforce use the same projected body area and air-density scale. */
    int area = fixedMulQ12(physics->width, physics->height);
    physics->dragArea = fixedMulQ12(area, fixedMulQ12(g_airDensity / 2, (spec->drag << 12) / 100));
    physics->downforceAreas[0] =
        fixedMulQ12(area, fixedMulQ12(g_airDensity / 2, (spec->downforces[0] << 12) / 100));
    physics->downforceAreas[1] =
        fixedMulQ12(area, fixedMulQ12(g_airDensity / 2, (spec->downforces[1] << 12) / 100));
    physics->dragArea += (physics->downforceAreas[0] + physics->downforceAreas[1]) / 10;

    physics->brakeTorques[0] = spec->brakeStrength[0] * (10 * KGF_SCALE) / 4096;
    physics->brakeTorques[1] = spec->brakeStrength[1] * (10 * KGF_SCALE) / 4096;
    physics->handbrakeTorque = spec->handbrakeStrength * (10 * KGF_SCALE) / 4096;
    if (spec->brakeStrength[0] != 0 && spec->brakeStrength[1] != 0) {
        for (int i = 0; i < 2; ++i) {
            physics->inverseBrakeForces[i] =
                fixedDivQ12(physics->transmission.tireRadii[i], physics->brakeTorques[i]);
        }
    }

    for (int i = 0; i < 2; ++i) {
        int gain;
        if (i == 0)
            gain = spec->brakeSlipGains[0];
        else
            gain = spec->brakeSlipGains[1];
        physics->brakeSlipGains[i] = (gain << 12) / 10;
    }

    physics->stabilityGain = (spec->stabilityGain << 12) / 100;
    physics->stabilityThreshold = (spec->stabilityThreshold << 12) / 100;
    physics->tractionScale = (spec->tractionScale << 12) / 10;
    physics->tractionBias = (spec->tractionBias << 12) / 100;
    physics->tractionGain = (spec->tractionGain << 12) / 10;

    physics->steeringAngle = (spec->steeringAngle << 12) / 360;
    physics->countersteeringAngle = (spec->countersteeringAngle << 12) / 360;
    physics->steeringRate = spec->steeringRate * (10 << 12) / 360;

    unsigned char pointCount = spec->steeringPointCount;
    unsigned char *speeds = spec->steeringSpeeds;
    unsigned char *angles = spec->steeringAngles;
    for (int i = 0; i < pointCount; ++i) {
        physics->steeringSpeeds[i] = speeds[i] << 7;
        physics->steeringAngles[i] = (angles[i] << 12) / 1800;
    }
    physics->steeringCurve.count = pointCount;
    physics->steeringCurve.x = physics->steeringSpeeds;
    physics->steeringCurve.y = physics->steeringAngles;

    /* The front wheels turn about one point on the line of the rear axle. */
    int wheelbase = physics->axleDistances[0] + physics->axleDistances[1];
    int halfTrack = physics->halfTracks[0];
    physics->innerSteeringScale = ATAN2_Q12(wheelbase, wheelbase - halfTrack) << 3;
    physics->outerSteeringScale = ATAN2_Q12(wheelbase, wheelbase + halfTrack) << 3;

    physics->cambers[0] = -((spec->cambers[0] << 12) / 360) / 10;
    physics->cambers[1] = -((spec->cambers[1] << 12) / 360) / 10;

    for (unsigned int i = 0; i < 2; ++i)
        physics->toes[i] = spec->toes[i] - 128;

    /* Four units are 1 kg m2. Yaw is divided by 2 pi, from radians to turns, but pitch and roll
       aren't, so the body gives way in them as if it had 2 pi times less inertia. */
    int inertia;
    if (spec->yawInertia == 0)
        inertia = 24000;
    else
        inertia = spec->yawInertia * 400;
    physics->inverseYawInertia = fixedDivQ12Shift(INVERSE_TWO_PI, clampYawInertia(inertia), 7);
    if (spec->pitchInertia == 0)
        inertia = 16000;
    else
        inertia = spec->pitchInertia * 400;
    physics->pitchGains[0] = fixedDivQ12Shift(physics->axleDistances[0], inertia, 4);
    physics->pitchGains[1] = fixedDivQ12Shift(physics->axleDistances[1], inertia, 4);
    if (spec->rollInertia == 0)
        inertia = 8000;
    else
        inertia = spec->rollInertia * 400;
    inertia = clampRollInertia(inertia);
    physics->rollGains[0] = fixedDivQ12Shift(physics->halfTracks[0], inertia, 4);
    physics->rollGains[1] = fixedDivQ12Shift(physics->halfTracks[1], inertia, 4);

    initializeAxleSuspension(&physics->suspensions[0], &spec->suspensions[0],
                             spec->damperPercents[0], flags);
    initializeAxleSuspension(&physics->suspensions[1], &spec->suspensions[1],
                             spec->damperPercents[1], flags);

    physics->axleHeights[0] = (spec->rideHeights[0] << 12) / 1000;
    physics->axleHeights[1] = (spec->rideHeights[1] << 12) / 1000;
    physics->centerHeight = ((physics->axleHeights[0] * physics->frontWeight) >> 12) +
                            ((physics->axleHeights[1] * physics->rearWeight) >> 12);
    int height = physics->centerHeight;
    if (height > 819)                   /* 20 cm */
        height = 819;
    /* The centre of gravity is higher than the axles, by up to 13 cm. */
    short transferHeight =
        (((unsigned short)((height - 225) * 230 / 594 + 50) - 150) << 12) / 1000;
    if (transferHeight < 0)
        transferHeight = 0;
    transferHeight += physics->centerHeight;
    physics->lateralTransfer = fixedDivQ12(transferHeight, physics->track) / 2;
    physics->longitudinalTransfer = fixedDivQ12(transferHeight, physics->wheelbase) / 2;

    int kilograms = adjustLowCarMass(spec->mass);
    physics->mass = kilograms << 2;
    physics->inverseMass = fixedDivQ12(4096, physics->mass);
    physics->weight = fixedMulQ12(physics->mass, GRAVITY);
    int sprungMass = physics->mass - ((physics->suspensions[0].unsprungMass +
                                       physics->suspensions[1].unsprungMass) << 1);
    if (sprungMass > 0) {
        physics->inverseSprungMass = fixedDivQ12(4096, sprungMass);
        physics->sprungWeights[0] =
            fixedMulQ12(fixedMulQ12(sprungMass, GRAVITY), physics->frontWeight);
        physics->sprungWeights[1] =
            fixedMulQ12(fixedMulQ12(sprungMass, GRAVITY), physics->rearWeight);
        int ratio = fixedDivQ12(sprungMass, physics->mass);
        /* Only the second line uses the ratio. */
        physics->lateralTransfer = (sprungMass * physics->lateralTransfer) >> 12;
        physics->longitudinalTransfer = (ratio * physics->longitudinalTransfer) >> 12;
    }

    for (int i = 0; i < 2; ++i)
        computeSuspensionTravelLimits(physics, &physics->suspensions[i], spec, i, flags);
    finalizeCarSpeedParameters(physics, flags);
    return 0;
}

/* The force of all tires at the peak of their grip, straight ahead. */
void computeCarPeakGripForce(CarPhysics *physics, const AiDriverSettings *settings)
{
    int front = settings->frontGripShare;
    int grip = fixedSumProductsQ12(front, physics->tires[0].gripScale,
                                   4096 - front, physics->tires[1].gripScale);
    int scaled = fixedMulQ12(grip, GRAVITY);
    physics->inverseGrip = fixedDivQ12(4096, scaled);
    int sum = interpolateCurve(&physics->tires[0].slipForces.lateralCurve, 0);
    sum += interpolateCurve(&physics->tires[1].slipForces.lateralCurve, 0);
    physics->peakGripForce = fixedMulQ12(sum / 2, scaled);
    physics->inversePeakGripForce = fixedDivQ12(4096, physics->peakGripForce);
}

unsigned char g_springRateLow = 10;
unsigned char g_springRateHigh = 192;
