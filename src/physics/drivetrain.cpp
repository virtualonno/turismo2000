#include "car_simulation.h"
#include "environment.h"

/* Speeds up to this, 0.06 km/h, count as none. */
enum {
    STANDSTILL = 70,
    MAXIMUM_YAW_VELOCITY = 1 << 19          /* one turn a second */
};

/* Clutch torque multiplier over slip speed: 1.0x up to 500 rpm, scaling to 9/8x
   from 1,500 rpm onward. */
int computeSpeedDifferenceGain(int speed)
{
    int difference;
    if (speed < 0)
        difference = -speed;
    else
        difference = speed;
    difference -= RPM(500);
    if (difference < 0)
        difference = 0;
    difference = mulQ12Floor(difference, (512 << 12) / RPM(1000)) + 4096;
    if (difference >= 4096 + 512)
        difference = 4096 + 512;
    return difference;
}

/* Crankshaft speed demanded by the driven axles in the current gear. */
extern "C" int computeGearedEngineSpeed(CarState *car)
{
    int speed = 0;
    switch (car->physics.transmission.driveType) {
    case DRIVE_REAR:
    case DRIVE_REAR_CLUTCH:
    case DRIVE_REAR_CONTROLLED:
        speed = car->axleSpeeds[1];
        break;
    case DRIVE_FRONT:
    case DRIVE_FRONT_VISCOUS:
        speed = car->axleSpeeds[0];
        break;
    case DRIVE_ALL:
        speed = (car->axleSpeeds[0] + car->axleSpeeds[1]) / 2;
        break;
    case DRIVE_ALL_LOCKING:
        speed = car->axleSpeeds[1] + mulShiftWide<12>(car->physics.transmission.torqueSplit,
                                                      car->axleSpeeds[0] - car->axleSpeeds[1]);
        break;
    }
    if (!car->gear)
        speed = -speed;
    if (speed <= 0)
        return 0;
    speed = mulQ12Floor(car->physics.transmission.ratios[car->gear], speed);
    return mulQ12Floor(speed, INVERSE_TWO_PI);
}

void updateGearedRpm(CarState *car)
{
    int minimum = car->physics.engine.minimumRpm - 1;
    int rpm = ((long)car->engineSpeed * 60) >> 12;
    if (rpm < minimum)
        rpm = minimum;
    car->rpm = rpm;
}

void updateGearedDriveState(CarState *car)
{
    switch (car->driveState) {
    case DRIVE_DISENGAGED:
        if (car->clutchEngagement) {
            if ((car->speed > 10 * KMH && car->gear) || (car->speed < -10 * KMH && !car->gear)) {
                if (car->throttleDemand > 1024)
                    car->driveState = DRIVE_SHIFTING;
            } else if (car->rpm > car->physics.transmission.idleRpm) {
                car->driveState = DRIVE_ENGAGING;
            } else {
                car->clutchEngagement = 0;
            }
        }
        break;
    case DRIVE_ENGAGED:
        if (!car->clutchEngagement)
            car->driveState = DRIVE_DISENGAGED;
        else if (car->physics.transmission.gearCount == GEARS_VARIABLE)
            car->targetEngineSpeed = computeGearedEngineSpeed(car);
        break;
    }
    if (car->driveState == DRIVE_ENGAGING || car->driveState == DRIVE_SHIFTING) {
        car->previousEngineSpeed = car->engineSpeed;
        car->targetEngineSpeed = computeGearedEngineSpeed(car);
        if (car->driveState == DRIVE_SHIFTING) {
            if (car->targetEngineSpeed < car->previousEngineSpeed)
                car->throttleDemand = 0;
            else
                car->throttleDemand = 4096;
        }
    }
}

void updateSingleGearDriveState(CarState *car)
{
    if (car->clutchEngagement == 0)
        car->driveState = DRIVE_DISENGAGED;
    else
        car->driveState = DRIVE_ENGAGED;
}

extern "C" void prepareWheelDrives(CarState *car)
{
    CarPhysics *physics = &car->physics;
    unsigned int i;

    car->previousEngineSpeed = car->targetEngineSpeed = 0;
    if (car->physics.transmission.gearCount == GEARS_REGULATED)
        updateSingleGearDriveState(car);
    else
        updateGearedDriveState(car);

    WheelDrive *drive = car->drives;
    unsigned short brake = car->handbrakeInput;
    for (i = 0; i < 4; ++i)
        drive[i].brakeForce = car->wheels[i].brakeInput * physics->brakeTorques[i >> 1] >> 12;

    short rear = (short)brake * physics->handbrakeTorque >> 12;
    for (i = 2; i < 4; ++i)
        drive[i].brakeForce += rear;

    for (unsigned int j = 0; j < 4; ++j) {
        CarWheelState *wheel = &car->wheels[j];
        int flags = drive[j].brakeForce ? WHEEL_BRAKING : 0;
        if (!wheel->load)
            flags |= WHEEL_AIRBORNE;
        wheel->flags = flags;
    }
}

void computeLongitudinalSlip(WheelDrive *drive, CarWheelState *wheel, int speed)
{
    int rotation = wheel->speed;
    drive->mode = 0;
    if (rotation >= -STANDSTILL && rotation <= STANDSTILL) {
        if (rotation < speed) {
            drive->slip = 4096;
            drive->direction = -1;
        } else if (rotation > speed) {
            drive->slip = 4096;
            drive->direction = 1;
        } else {
            drive->slip = 0;
            drive->direction = 0;
        }
        drive->mode = -1;
    } else if (rotation > 0) {
        if (rotation >= speed) {
            drive->slip = (long)mulShiftWide<12>(wheel->slipGain, speed - rotation) * 4096 /
                          rotation;
            drive->direction = 1;
            drive->mode = 1;
        } else {
            if (speed >= -STANDSTILL && speed <= STANDSTILL)
                drive->slip = 0;
            else
                drive->slip = (long)mulShiftWide<12>(wheel->slipGain, speed - rotation) * 4096 /
                              speed;
            drive->direction = -1;
            drive->mode = -1;
        }
    } else {
        if (rotation <= speed) {
            drive->slip = (long)mulShiftWide<12>(wheel->slipGain, speed - rotation) * 4096 /
                          rotation;
            drive->direction = -1;
            drive->mode = 1;
        } else {
            if (speed >= -STANDSTILL && speed <= STANDSTILL)
                drive->slip = 0;
            else
                drive->slip = (long)mulShiftWide<12>(wheel->slipGain, speed - rotation) * 4096 /
                              speed;
            drive->direction = 1;
            drive->mode = -1;
        }
    }
    if (drive->slip > 4096)
        drive->slip = 4096;
    else if (drive->slip < -4096)
        drive->slip = -4096;

    if (!drive->mode) {
        drive->slip = 0;
    } else {
        int magnitude = drive->mode > 0 ? rotation : speed;
        if (magnitude < 0)
            magnitude = -magnitude;
        if (magnitude < 20 * KMH) {
            magnitude = magnitude * ((1 << 24) / (20 * KMH)) >> 12;
            drive->slip = mulShift<12>(magnitude, drive->slip);
        }
    }
}

void updateLongitudinalSlipRatios(CarState *car)
{
    for (unsigned int i = 0; i < 4; ++i) {
        CarWheelState *wheel = &car->wheels[i];
        WheelDrive *drive = &car->drives[i];
        int speed = mulShiftWide<12>(drive->cosine, wheel->velocityX)
                  - mulShiftWide<12>(drive->sine, wheel->velocityY);
        computeLongitudinalSlip(drive, wheel, speed);
        wheel->slip = drive->slip;
    }
}

extern "C" void evaluateTireSlipCurves(CarState *car)
{
    CarPhysics *physics = &car->physics;
    for (unsigned int i = 0; i < 4; ++i) {
        CarTire *tire = &physics->tires[i >> 1];
        interpolateCurvePair(&tire->longitudinalCurve, &tire->slipForces.lateralCurve,
                             car->drives[i].slip, &car->drives[i].coefficient,
                             &car->wheels[i].lateralLimit);
        int slip = car->drives[i].slip;
        if (slip < 0)
            slip = -slip;
        car->wheels[i].slipMagnitude = slip;
    }
}

extern "C" void computeLongitudinalTireForces(CarState *car)
{
    for (unsigned int i = 0; i < 4; ++i) {
        CarWheelState *wheel = &car->wheels[i];
        WheelDrive *drive = &car->drives[i];
        int force = ((long)drive->coefficient * wheel->grip) >> 12;
        if (drive->direction < 0)
            force = -force;
        int torque = mulShiftWide<12>(wheel->slipGain, force);
        int drivingTorque, brakingTorque, drivingForce, brakingForce;
        if (drive->mode >= 0) {
            drivingTorque = torque;
            drivingForce = force;
            brakingForce = 0;
            brakingTorque = 0;
        } else {
            brakingTorque = torque;
            brakingForce = force;
            drivingForce = 0;
            drivingTorque = 0;
        }
        /* The slip mode chooses whether this tire force is driving or braking. */
        drive->drivingTorque = drivingTorque;
        drive->brakingTorque = brakingTorque;
        wheel->drivingForce = drivingForce;
        wheel->brakingForce = brakingForce;
    }
}

extern "C" void updateEngineSpeed(RaceVehicle *vehicle, CarState *car)
{
    CarPhysics *physics = &car->physics;
    CarTransmission *transmission = &physics->transmission;
    EngineCurve *engine = &physics->engine;
    if (!car->driveState) {
        int idle = RPM(engine->minimumRpm);
        int torque = computeEngineOutput(vehicle, car, car->throttleDemand);
        int acceleration = mulShiftWide<12>(torque, transmission->inverseEngineInertia);
        car->engineSpeed += mulShiftWide<16>(vehicle->timeStep, acceleration);
        if (car->engineSpeed < idle)
            car->engineSpeed = idle;
    } else {
        int speed = computeGearedEngineSpeed(car);
        if (car->driveState == DRIVE_ENGAGED) {
            if (transmission->gearCount == GEARS_VARIABLE)
                car->engineSpeed = car->ratioScale * speed >> 12;
            else
                car->engineSpeed = speed;
        } else if (car->driveState == DRIVE_ENGAGING || car->driveState == DRIVE_SHIFTING) {
            if ((car->targetEngineSpeed >= car->previousEngineSpeed &&
                 car->engineSpeed >= speed) ||
                (car->targetEngineSpeed <= car->previousEngineSpeed &&
                 car->engineSpeed <= speed)) {
                car->driveState = DRIVE_ENGAGED;
                car->engineSpeed = speed;
                car->shiftTimer = FRAME_RATE / 5;
            }
            if (car->driveState == DRIVE_SHIFTING &&
                car->targetEngineSpeed <= RPM(physics->engine.minimumRpm))
                car->driveState = DRIVE_DISENGAGED;
            if (car->driveState == DRIVE_ENGAGING && car->brakeInput == 4096 &&
                car->engineSpeed < RPM(physics->engine.minimumRpm + 500))
                car->driveState = DRIVE_DISENGAGED;
        }
        if (car->engineSpeed < 0)
            car->engineSpeed = 0;
        else if (car->engineSpeed >= RPM(physics->engine.maximumRpm + 10))
            car->engineSpeed = RPM(physics->engine.maximumRpm + 10);
    }
    updateGearedRpm(car);
}

void applyNextGear(CarState *car)
{
    int next = determineNextGear(car, &car->gearRequest);
    if (next == -1)
        return;
    if (car->driveState) {
        if (next != 0 && car->gear != 0)
            car->driveState = DRIVE_SHIFTING;
        else
            car->driveState = DRIVE_ENGAGING;
    }
    setCarGear(car, next);
}

void updateSingleGearRpm(CarState *car)
{
    car->rpm = ((long)car->engineSpeed * 60) >> 12;
}

void applyDriveDirection(CarState *car)
{
    int next = -1;
    int gear = car->gear;
    if (car->gearRequest.reverse) {
        if (gear)
            next = 0;
    } else if (car->speed > KMH || car->throttleDemand) {
        if (!gear)
            next = 1;
    } else if (car->speed < -KMH) {
        if (gear)
            next = 0;
    }
    if (next != -1) {
        setCarGear(car, next);
        if (car->physics.transmission.gearCount == GEARS_VARIABLE)
            car->driveState = DRIVE_ENGAGING;
    }
}

extern "C" void integrateLongitudinalMotion(RaceVehicle *vehicle, CarState *car)
{
    int drive = 0;
    for (int i = 0; i < 4; ++i)
        drive += mulShift<12>(car->drives[i].cosine, car->wheels[i].drivingForce);
    car->driveForce += drive;
    car->driveForce += car->rollingResistance;

    /* Only grounded, free-rolling wheels add their rotational mass here. */
    short extraMass = 0;
    for (int i = 0; i < 4; ++i) {
        if (!(car->wheels[i].flags & (WHEEL_AIRBORNE | WHEEL_COUPLED | WHEEL_DRIVEN)))
            extraMass += car->physics.transmission.wheelMasses[i >> 1];
    }
    if (extraMass)
        car->effectiveInverseMass = (1 << 24) / (extraMass + car->physics.mass);
    else
        car->effectiveInverseMass = car->physics.inverseMass;
    car->accelerations[0] +=
        mulShiftWide<12>(car->driveForce + car->longitudinalForceAdjustment + car->aeroDrag,
                         car->effectiveInverseMass);
    car->speed += mulShiftWide<16>(car->accelerations[0], vehicle->timeStep);
    if (!car->speed)
        return;

    int brake = 0;
    for (int i = 0; i < 4; ++i) {
        brake += mulShift<12>(car->drives[i].cosine, car->wheels[i].brakingForce);
        /* The first wheel's force stands in for all four. */
        brake -= mulShift<12>(car->drives[i].sine, car->wheels[0].lateralForce);
    }
    int decel = mulShift<12>(car->effectiveInverseMass, brake);
    int speedDelta = mulShiftWide<16>(decel, vehicle->timeStep);
    int next = car->speed + speedDelta;
    if ((car->speed ^ next) >= 0) {
        car->driveForce += brake;
        car->accelerations[0] += decel;
    } else {
        next = 0;
        speedDelta = -car->speed;
        car->accelerations[0] += mulShiftWide<12>(car->inverseTimeStep, speedDelta);
    }
    car->speed = next;
}

int evaluateLateralGripCurve(const CurveShort *curve, int angle)
{
    short folded;
    int sign;
    if (angle < -1024) {
        folded = angle + 2048;
        sign = -1;
    } else if (angle < 0) {
        folded = -angle;
        sign = -1;
    } else if (angle < 1024) {
        folded = angle;
        sign = 1;
    } else {
        folded = 2048 - angle;
        sign = 1;
    }
    return sign * interpolateCurve(curve, folded);
}

static inline int applyGrip(CarWheelState *wheel, int force)
{
    force = mulShiftWide<12>(wheel->slipStrength, force);
    int limit = wheel->lateralLimit;
    if (force > limit)
        force = limit;
    else if (force < -limit)
        force = -limit;
    wheel->lateralSlip = force < 0 ? -force : force;
    force = mulShift<12>(wheel->grip, force);
    return force;
}

void computeLateralForces(CarState *car)
{
    CarPhysics *physics = &car->physics;
    for (unsigned int i = 0; i < 4; ++i) {
        CarWheelState *wheel = &car->wheels[i];
        if (!wheel->slipStrength) {
            wheel->lateralForce = 0;
            wheel->lateralSlip = 0;
            continue;
        }
        int direction = wheel->slipAngle;
        if (wheel->speed > 0) {
            int angle = getAngleDifference(wheel->steeringAngle, direction);
            int force = evaluateLateralGripCurve(&physics->tires[i >> 1].slipAngleCurve, angle);
            wheel->lateralForce = applyGrip(wheel, force);
        } else {
            int angle = getAngleDifference(wheel->steeringAngle + 2048, direction);
            int force = evaluateLateralGripCurve(&physics->tires[i >> 1].slipAngleCurve, angle);
            wheel->lateralForce = -applyGrip(wheel, force);
        }
    }
}

extern "C" void updateYawAndLateralAcceleration(RaceVehicle *vehicle, CarState *car)
{
    const CarPhysics *physics = &car->physics;
    if (car->airborne) {
        car->accelerations[1] = 0;
        car->lateralLoad = 0;
        return;
    }

    short right[4], ahead[4];       /* where the wheels are */
    right[0] = -physics->halfTracks[0];
    ahead[0] = physics->axleDistances[0];
    right[1] = physics->halfTracks[0];
    ahead[1] = physics->axleDistances[0];
    right[2] = -physics->halfTracks[1];
    ahead[2] = -physics->axleDistances[1];
    right[3] = physics->halfTracks[1];
    ahead[3] = -physics->axleDistances[1];

    int lateral = 0, moment = 0;
    for (unsigned int i = 0; i < 4; ++i) {
        CarWheelState *wheel = &car->wheels[i];
        WheelDrive *drive = &car->drives[i];
        int side = wheel->lateralForce;
        int force = wheel->drivingForce + wheel->brakingForce;
        int across = -mulShiftWide<12>(drive->cosine, side) -
                     mulShiftWide<12>(drive->sine, force);
        int along = mulShiftWide<12>(drive->cosine, force) - mulShiftWide<12>(drive->sine, side);
        lateral += across;
        moment += mulShiftWide<12>(right[i], along) - mulShiftWide<12>(ahead[i], across);
    }

    int change = mulShiftWide<12>(physics->inverseYawInertia, moment);
    car->yawVelocity += mulShiftWide<16>(vehicle->timeStep, change);
    if (car->yawVelocity > MAXIMUM_YAW_VELOCITY)
        car->yawVelocity = MAXIMUM_YAW_VELOCITY;
    else if (car->yawVelocity < -MAXIMUM_YAW_VELOCITY)
        car->yawVelocity = -MAXIMUM_YAW_VELOCITY;
    car->accelerations[1] =
        mulShiftWide<12>(lateral - car->lateralForceAdjustment, physics->inverseMass);
    car->lateralLoad = mulShiftWide<12>(car->accelerations[1], physics->inversePeakGripForce);
}

extern "C" void integrateBodyVelocity(RaceVehicle *vehicle, CarState *car)
{
    if (car->countdownActive || car->startDelay || car->drivingMode == AI_MODE_STOPPED) {
        car->driveForce = 0;
        car->yawVelocity = 0;
        car->velocity[0] = 0;
        car->velocity[1] = 0;
        if (!car->startDelay) {
            car->pitchVelocity = 0;
            car->rollVelocity = 0;
            car->velocity[2] = 0;
        }
        return;
    }
    if (!car->airborne) {
        if (car->speed > -KMH && car->speed < KMH &&
            !car->wheels[0].slipStrength && !car->wheels[1].slipStrength &&
            !car->wheels[2].slipStrength && !car->wheels[3].slipStrength &&
            ((car->wheels[0].flags & WHEEL_BRAKING) || (car->wheels[1].flags & WHEEL_BRAKING) ||
             (car->wheels[2].flags & WHEEL_BRAKING) || (car->wheels[3].flags & WHEEL_BRAKING))) {
            car->yawVelocity = 0;
            car->velocity[0] = 0;
            car->velocity[1] = 0;
            car->driveForce = 0;
            car->accelerations[0] = 0;
            car->accelerations[1] = 0;
            car->lateralLoad = 0;
            car->speed = 0;
            car->lateralSpeed = 0;
        } else {
            int forward = mulShiftWide<16>(car->accelerations[0], vehicle->timeStep);
            int lateral = mulShiftWide<16>(car->accelerations[1], vehicle->timeStep);
            for (int i = 0; i < 2; ++i) {
                int &velocity = car->velocity[i];
                velocity += mulShift<12>(forward, car->axes[0][i]) +
                            mulShift<12>(lateral, car->axes[1][i]);
            }
        }
    }
    if (car->overlapCorrection[0] || car->overlapCorrection[1]) {
        int scale = car->physics.inverseMass;
        for (int i = 0; i < 2; ++i) {
            int accel = mulShiftWide<12>(car->overlapCorrection[i], scale);
            car->velocity[i] += mulShiftWide<16>(vehicle->timeStep, accel);
        }
    }
}

void updateRollingResistance(CarState *car)
{
    int total = 0;
    car->longitudinalForceAdjustment = 0;
    car->driveForce = 0;
    car->lateralForceAdjustment = 0;
    car->accelerations[0] = 0;
    for (int i = 0; i < 4; ++i) {
        total += mulQ12Floor(car->wheels[i].load,
                             g_surfaceResistanceScale[car->wheels[i].surface]);
    }
    /* Rolling resistance always opposes the signed longitudinal speed. */
    int speed = car->speed;
    if (speed > 0)
        car->rollingResistance =
            -mulQ12Floor(interpolateIntCurve(&g_resistanceCurve, speed), total);
    else if (speed < 0)
        car->rollingResistance =
            mulQ12Floor(interpolateIntCurve(&g_resistanceCurve, -speed), total);
    else
        car->rollingResistance = 0;
}

void updateDrivetrainAndTireForces(RaceVehicle *vehicle, CarState *car)
{
    prepareWheelDrives(car);
    updateRollingResistance(car);
    evaluateTireSlipCurves(car);
    computeLongitudinalTireForces(car);
    computeLateralForces(car);
    integrateLongitudinalMotion(vehicle, car);
    computeWheelReactionForces(car);
    applySteeringBiasedLsdTorque(car);
    updateAxleDriveTorques(vehicle, car);
    updateWheelDifferentials(vehicle, car);
    if (car->physics.transmission.gearCount == GEARS_REGULATED) {
        updateSingleGearRpm(car);
        applyDriveDirection(car);
    } else if (car->physics.transmission.gearCount == GEARS_VARIABLE) {
        updateEngineSpeed(vehicle, car);
        applyDriveDirection(car);
    } else {
        updateEngineSpeed(vehicle, car);
        applyNextGear(car);
    }
    updateYawAndLateralAcceleration(vehicle, car);
    integrateBodyVelocity(vehicle, car);
}

int findPeakFrontLateralForceAngle(CarPhysics *physics)
{
    int bestDegrees = 90;
    int bestForce = 0;
    int steeringAngle = 0;
    for (int degrees = -45; degrees <= 45; ++degrees) {
        int angle = DEGREES(degrees);
        int grip = evaluateLateralGripCurve(&physics->tires[0].slipAngleCurve,
                                            angle - steeringAngle);
        int force = fixedMulQ12(cosineQ12(angle), grip);
        if (force > bestForce) {
            bestForce = force;
            bestDegrees = degrees;
        }
    }
    return DEGREES(bestDegrees);
}
