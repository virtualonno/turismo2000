#include "car_simulation.h"

enum { LOCKED_COUPLING = 0x7fffffff };      /* instead of a limit of the torque */

/* Continuously variable gearbox: steps ratio toward target engine speed;
   ratios[2] is the lowest share of gear 1 that it can reach. */
int computeVariableRatioEngineOutput(RaceVehicle *vehicle, CarState *car)
{
    const CarTransmission *transmission = &car->physics.transmission;
    int ratio = 4096;
    if (car->gear == 1 && car->driveState == DRIVE_ENGAGED) {
        ratio = ((long)car->engineSpeed << 12) / car->targetEngineSpeed;
        if (ratio > 4096)
            ratio = 4096;
        else if (ratio < transmission->ratios[2])
            ratio = transmission->ratios[2];
        int limit = RPM(transmission->downshiftRpms[0]);
        int target = 4096;
        if (limit < car->targetEngineSpeed) {
            target = ((long)limit << 12) / car->targetEngineSpeed;
            if (target < transmission->ratios[2])
                target = transmission->ratios[2];
        }
        if (target != ratio) {
            int step = (short)(vehicle->timeStep >> 7);
            step = (step * car->throttleDemand) >> 12;
            if (ratio < target) {
                ratio += step;
                if (ratio > target)
                    ratio = target;
            } else {
                ratio -= step;
                if (ratio < target)
                    ratio = target;
            }
        }
    }
    car->ratioScale = ratio;
    int throttle = car->throttleDemand;
    int output = computeThrottleOutput(car, throttle);
    car->boostGain = throttle;
    return mulShiftWide<12>(ratio, output);
}

/* Speed-regulated single-gear drive: opens throttle to track target engine speed
   for the current vehicle speed. */
int computeSpeedRegulatedDriveTorque(RaceVehicle *vehicle, CarState *car)
{
    const CarTransmission *transmission = &car->physics.transmission;
    int drive, torque, loss, target, throttle, output;
    short load;
    int engineLevel, exhaustLevel;

    drive = mulShiftWide<12>(car->axleSpeeds[transmission->drivenAxle],
                             transmission->ratios[car->gear] * INVERSE_TWO_PI >> 12);
    if (car->gear == 0)
        drive = -drive;
    torque = (long)car->throttleDemand * KGF(30) >> 12;
    loss = drive * KGF(20) / RPM(5000);
    load = 0;
    if (car->gear == 1)
        load = car->throttleDemand;
    target = 0;
    if (car->speed >= 3 * KMH) {
        if (car->speed < 10 * KMH)
            target = RPM(1000);
        else if (car->speed > 130 * KMH)
            target = RPM(transmission->redlineRpm);
        else
            target = (long)(car->speed - 10 * KMH) * RPM(transmission->redlineRpm - 1000) /
                         (120 * KMH) + RPM(1000);
    }
    target = load * target >> 12;
    if (target <= RPM(999))
        target = 0;
    throttle = mulQ12Floor(target - car->engineSpeed, (4096 << 12) / RPM(1000));
    if (throttle > 4096)
        throttle = 4096;
    else if (throttle < 0)
        throttle = 0;
    output = computeThrottleOutput(car, throttle);
    car->boostGain = throttle;
    car->engineSpeed += mulShiftWide<16>(
        vehicle->timeStep, mulShiftWide<12>(output, transmission->inverseEngineInertia));
    if (target == 0 && car->engineSpeed < RPM(500))
        car->engineSpeed /= 2;
    if (car->engineSpeed > RPM(1000) && drive > RPM(500)) {
        output = car->engineTorque - output;
        output = mulQ12Floor(load, output);
        torque += output * car->engineSpeed / drive;
    }

    engineLevel = 0;
    exhaustLevel = 0;
    if (car->engineSpeed > RPM(100)) {
        exhaustLevel = (car->boostGain * 3 + 4096) >> 7;
        engineLevel = (car->engineSpeed << 6) / RPM(4000);
    }
    car->exhaustLevel = exhaustLevel;
    car->engineLevel = engineLevel;
    car->boostLevel = 0;
    car->peakTurboRpm = 0;
    if (car->clutchEngagement && car->brakeInput) {
        car->boostLevel = 64;
        if (drive < 0)
            drive = -drive;
        car->peakTurboRpm = (long)drive * 60 >> 12;
    }
    return torque - loss;
}

/* What the ground and the brake do to each wheel. */
extern "C" void computeWheelReactionForces(CarState *car)
{
    for (int i = 0; i < 4; ++i) {
        WheelDrive *drive = &car->drives[i];
        drive->result = -mulShiftWide<12>(car->physics.transmission.tireRadii[i >> 1],
                                          drive->drivingTorque + drive->brakingTorque);
        int speed = car->wheels[i].speed;
        if (speed) {
            if (speed > 0)
                drive->result -= drive->brakeForce;
            else
                drive->result += drive->brakeForce;
        }
    }
}

/* The two differentials that turn the car: torque goes to the outer wheel until its speed is
   far enough from the inner one's. */
extern "C" void applySteeringBiasedLsdTorque(CarState *car)
{
    for (int axle = 0; axle < 2; ++axle) {
        switch (car->physics.transmission.differentials[axle]) {
        case DIFFERENTIAL_FREE:
        case DIFFERENTIAL_RIGID:
        case DIFFERENTIAL_NORMAL:
        case DIFFERENTIAL_MECHANICAL:
        case DIFFERENTIAL_HELICAL:
        case DIFFERENTIAL_VISCOUS:
            continue;
        case DIFFERENTIAL_YAW:
        case DIFFERENTIAL_TORQUE:
            break;
        default:
            continue;
        }
        if (car->speed < 10 * KMH)
            continue;
        int amount = car->yawDeficit * car->physics.transmission.preloads[axle] >> 12;
        if (!amount)
            continue;
        CarWheelState *left = &car->wheels[axle * 2];
        CarWheelState *right = &car->wheels[axle * 2 + 1];
        WheelDrive *leftDrive = &car->drives[axle * 2];
        WheelDrive *rightDrive = &car->drives[axle * 2 + 1];
        int average = (left->speed + right->speed) / 2;
        int shift = average / 8;
        if (car->steeringAngle > 0)
            average += shift;
        else if (car->steeringAngle < 0)
            average -= shift;
        int gain = amount * 7 / 16;
        int loss = amount * 9 / 16;
        if (right->speed < average) {
            rightDrive->result += gain;
            leftDrive->result -= loss;
        } else if (average < right->speed) {
            rightDrive->result -= loss;
            leftDrive->result += gain;
        }
    }
}

/* For DRIVE_REAR_CONTROLLED: the share of the torque that may go to the front, by the
   difference in speed. In a bend it is smaller. */
int computeAxleTorqueTransferLimit(CarState *car, int drive, int front, int rear)
{
    int load = car->lateralLoad;
    int scale;
    if (load < 0)
        load = -load;
    if (load <= 1024)
        scale = 4096;
    else if (load >= 4096)
        scale = 1024;
    else
        scale = 4096 + 1024 - load;
    if (car->physics.transmission.couplingLimit) {
        if ((car->gear == 0 && car->driveState == DRIVE_ENGAGED) || !car->driveState)
            return LOCKED_COUPLING;
        if (scale == 4096 && (car->driveState == DRIVE_ENGAGING || car->brakeInput > 3072 ||
                              (drive > 0 && drive + rear > 0) || (drive < 0 && drive + rear < 0)))
            return LOCKED_COUPLING;
    }
    int frontSpeed = car->axleSpeeds[0];
    int rearSpeed = car->axleSpeeds[1];
    int limit = rearSpeed - frontSpeed;
    if (limit < 0)
        limit = -limit;
    limit = (long)car->physics.transmission.torqueSplit * limit >> 12;
    limit = (long)scale * limit >> 12;
    if (limit >= 4096)
        limit = car->physics.transmission.couplingLimit ? LOCKED_COUPLING : 4096;
    return limit;
}

enum CouplingState { COUPLING_NONE, COUPLING_SLIPPING, COUPLING_CENTER, COUPLING_LOCKED };

/* Distributes powertrain torque across both axles via the centre differential
   or coupling, then integrates axle speeds. */
extern "C" void updateAxleDriveTorques(RaceVehicle *vehicle, CarState *car)
{
    CarTransmission *transmission = &car->physics.transmission;
    int drive = 0;
    int force, limit, engineInertia, state, crossing, axle;
    int reactions[2], inertias[2];

    if (car->driveState) {
        switch (transmission->driveType) {
        case DRIVE_REAR:
        case DRIVE_REAR_CLUTCH:
        case DRIVE_REAR_CONTROLLED:
            car->wheels[2].flags |= WHEEL_DRIVEN;
            car->wheels[3].flags |= WHEEL_DRIVEN;
            break;
        case DRIVE_FRONT:
            car->wheels[0].flags |= WHEEL_DRIVEN;
            car->wheels[1].flags |= WHEEL_DRIVEN;
            break;
        case DRIVE_FRONT_VISCOUS:
            car->wheels[0].flags |= WHEEL_DRIVEN;
            car->wheels[1].flags |= WHEEL_DRIVEN;
            car->wheels[2].flags |= WHEEL_COUPLED;
            car->wheels[3].flags |= WHEEL_COUPLED;
            break;
        case DRIVE_ALL:
        case DRIVE_ALL_LOCKING:
            car->wheels[0].flags |= WHEEL_COUPLED;
            car->wheels[1].flags |= WHEEL_COUPLED;
            car->wheels[2].flags |= WHEEL_DRIVEN;
            car->wheels[3].flags |= WHEEL_DRIVEN;
            break;
        }
    }

    if (transmission->gearCount == GEARS_REGULATED) {
        drive = computeSpeedRegulatedDriveTorque(vehicle, car);
        if (!car->driveState)
            drive = 0;
    } else if (car->driveState) {
        int engine;
        if (transmission->gearCount == GEARS_VARIABLE)
            engine = computeVariableRatioEngineOutput(vehicle, car);
        else
            engine = computeEngineOutput(vehicle, car, car->throttleDemand);
        if (car->driveState == DRIVE_ENGAGED) {
            drive = engine;
        } else {
            if (car->driveState == DRIVE_SHIFTING)
                drive = transmission->shiftTorque;
            else if (engine > 0)
                drive = mulQ12Floor(computeSpeedDifferenceGain(car->previousEngineSpeed -
                                                               car->targetEngineSpeed), engine);
            else
                drive = transmission->engagementTorque;
            if (car->previousEngineSpeed < car->targetEngineSpeed)
                drive = -drive;
            car->engineSpeed += mulShiftWide<16>(
                vehicle->timeStep,
                mulShiftWide<12>(engine - drive, transmission->inverseEngineInertia));
        }
    }
    if (car->gear == 0)
        drive = -drive;
    drive = mulShiftWide<12>(drive, transmission->ratios[car->gear]);

    reactions[0] = car->drives[0].result + car->drives[1].result;
    reactions[1] = car->drives[2].result + car->drives[3].result;
    force = 0;
    state = COUPLING_NONE;
    switch (transmission->driveType) {
    case DRIVE_REAR:
    case DRIVE_FRONT:
        break;
    case DRIVE_FRONT_VISCOUS:
        state = COUPLING_SLIPPING;
        break;
    case DRIVE_ALL:
        state = COUPLING_CENTER;
        break;
    case DRIVE_REAR_CLUTCH:
    case DRIVE_REAR_CONTROLLED:
    case DRIVE_ALL_LOCKING:
        force = 0;
        if (transmission->driveType == DRIVE_ALL_LOCKING) {
            limit = mulShiftWide<12>(transmission->torqueSplit, drive);
        } else if (transmission->driveType == DRIVE_REAR_CLUTCH) {
            if (transmission->torqueSplit == 4096 || drive <= 0 ||
                (car->gear == 0 && car->driveState == DRIVE_ENGAGED))
                limit = LOCKED_COUPLING;
            else
                limit = (long)transmission->torqueSplit * drive >> 12;
        } else {
            limit = computeAxleTorqueTransferLimit(car, drive, reactions[0], reactions[1]);
            if (limit != LOCKED_COUPLING)
                limit = mulQ12Floor(limit, drive) / 2;
        }
        if (car->centerLocked) {
            if (limit == LOCKED_COUPLING) {
                state = COUPLING_LOCKED;
            } else {
                int slip = reactions[0] - reactions[1] - drive;
                if (slip < 0)
                    slip = -slip;
                if (slip > transmission->couplingLimit)
                    car->centerLocked = 0;
                else
                    state = COUPLING_LOCKED;
            }
        }
        if (!car->centerLocked) {
            if (limit != LOCKED_COUPLING) {
                force = limit;
            } else {
                int difference = car->axleSpeeds[1] - car->axleSpeeds[0];
                int forward = transmission->couplingLimit;
                int backward = -forward;
                force = difference < 0 ? backward : forward;
            }
            if (force)
                state = COUPLING_SLIPPING;
        }
        if (state) {
            car->wheels[0].flags |= WHEEL_COUPLED;
            car->wheels[1].flags |= WHEEL_COUPLED;
        }
        break;
    }

    engineInertia = 0;
    if (transmission->gearCount != GEARS_REGULATED && car->driveState == DRIVE_ENGAGED) {
        engineInertia = (transmission->engineInertia * transmission->ratios[car->gear]) >> 12;
        if (transmission->gearCount == GEARS_VARIABLE)
            engineInertia = (car->ratioScale * engineInertia) >> 12;
    }

    /* A locked pair takes the full step, without smoothing against the acceleration before. */
    if (state == COUPLING_LOCKED) {
        int previous, acceleration;
        acceleration = mulShiftWide<16>(
            vehicle->timeStep,
            ((long)(drive + reactions[0] + reactions[1]) << 16) /
                (transmission->inertias[0] + transmission->inertias[1] + engineInertia));
        previous = car->axleSpeeds[0];
        car->axleSpeeds[0] = previous + acceleration;
        if (car->drives[0].brakeForce + car->drives[1].brakeForce +
            car->drives[2].brakeForce + car->drives[3].brakeForce) {
            /* Braking must neither reverse the axle nor start it from rest. */
            if (mulQ12Floor(car->axleSpeeds[0], previous) < 0) {
                car->axleSpeeds[0] = 0;
                acceleration = 0;
            } else if (previous == 0) {
                car->axleSpeeds[0] = 0;
                acceleration = 0;
            }
        }
        car->wheels[3].acceleration = acceleration;
        car->wheels[1].acceleration = acceleration;
        car->axleSpeeds[1] = car->axleSpeeds[0];
        car->axleTorques[0] = drive / 2;
        car->axleTorques[1] = drive / 2;
    } else if (state == COUPLING_CENTER) {
        int mean, previous, acceleration, split, half, spin;
        mean = (car->axleSpeeds[0] + car->axleSpeeds[1]) / 2;
        acceleration = mulShiftWide<16>(
            ((long)(drive + reactions[0] + reactions[1]) << 16) /
                (transmission->inertias[0] + transmission->inertias[1] + engineInertia),
            vehicle->timeStep);
        /* For the motion of the two axles against each other below. */
        int timeStep = vehicle->timeStep, front = reactions[0];
        previous = mean;
        mean += (car->wheels[1].acceleration + acceleration) / 2;
        if (car->drives[0].brakeForce + car->drives[1].brakeForce +
            car->drives[2].brakeForce + car->drives[3].brakeForce) {
            if (mulQ12Floor(mean, previous) < 0) {
                mean = 0;
                acceleration = 0;
            } else if (previous == 0) {
                mean = 0;
                acceleration = 0;
            }
        }
        car->wheels[1].acceleration = acceleration;
        split = car->axleSpeeds[0] - car->axleSpeeds[1];
        spin = mulShiftWide<16>(
            mulShiftWide<8>(front - reactions[1] -
                                mulShiftWide<12>(car->physics.transmission.torqueSplit, split),
                            transmission->inverseInertia),
            timeStep);
        split /= 2;
        half = split;
        split += (car->wheels[3].acceleration + spin) / 2;
        if (half * split < 0) {
            split = 0;
            spin = -half;
        }
        car->wheels[3].acceleration = spin;
        car->axleSpeeds[0] = mean + split;
        car->axleSpeeds[1] = mean - split;
        car->axleTorques[0] = drive / 2;
        car->axleTorques[1] = drive / 2;
    } else {
        crossing = 0;
        switch (transmission->driveType) {
        case DRIVE_FRONT:
            inertias[0] = transmission->inertias[0] + engineInertia;
            inertias[1] = 0;
            car->axleTorques[0] = drive;
            car->axleTorques[1] = 0;
            break;
        case DRIVE_FRONT_VISCOUS: {
            int transfer;
            inertias[0] = transmission->inertias[0] + engineInertia;
            inertias[1] = transmission->inertias[1];
            transfer = mulShiftWide<12>(car->physics.transmission.torqueSplit,
                                        car->axleSpeeds[0] - car->axleSpeeds[1]);
            car->axleTorques[0] = drive - transfer;
            car->axleTorques[1] = transfer;
            break;
        }
        case DRIVE_ALL:
            break;
        case DRIVE_REAR:
            inertias[0] = 0;
            inertias[1] = transmission->inertias[1] + engineInertia;
            car->axleTorques[0] = 0;
            car->axleTorques[1] = drive;
            break;
        case DRIVE_REAR_CLUTCH:
        case DRIVE_REAR_CONTROLLED:
        case DRIVE_ALL_LOCKING:
            inertias[0] = transmission->inertias[0];
            inertias[1] = transmission->inertias[1] + engineInertia;
            car->axleTorques[0] = force;
            car->axleTorques[1] = drive - force;
            break;
        }
        if (state == COUPLING_SLIPPING)
            crossing = car->axleSpeeds[0] - car->axleSpeeds[1];
        /* The second wheel of each pair keeps the acceleration of the axle. */
        for (axle = 0; axle < 2; ++axle) {
            int acceleration, previous, wheel;
            if (transmission->differentials[axle]) {
                wheel = axle * 2;
                previous = car->axleSpeeds[axle];
                acceleration = 0;
                if (inertias[axle]) {
                    acceleration = mulShiftWide<16>(
                        ((long)(car->axleTorques[axle] + reactions[axle]) << 16) / inertias[axle],
                        vehicle->timeStep);
                }
                car->axleSpeeds[axle] +=
                    (car->getWheel(wheel + 1).acceleration + acceleration) / 2;
                if (car->drives[wheel].brakeForce + car->drives[wheel + 1].brakeForce) {
                    if (mulQ12Floor(car->axleSpeeds[axle], previous) < 0) {
                        car->axleSpeeds[axle] = 0;
                        acceleration = 0;
                    } else if (previous == 0) {
                        car->axleSpeeds[axle] = previous;
                        acceleration = 0;
                    }
                }
                car->getWheel(wheel + 1).acceleration = acceleration;
            }
        }
        if (state == COUPLING_SLIPPING) {
            int split = car->axleSpeeds[0] - car->axleSpeeds[1];
            if ((crossing > 0 && split <= 0) || (crossing < 0 && split >= 0)) {
                car->axleSpeeds[1 - transmission->drivenAxle] =
                    car->axleSpeeds[transmission->drivenAxle];
                if (transmission->driveType == DRIVE_REAR_CLUTCH ||
                    transmission->driveType == DRIVE_REAR_CONTROLLED)
                    car->centerLocked = 1;
            }
        }
    }
}

/* Brings the torque and the speed of each axle to its two wheels. */
extern "C" void updateWheelDifferentials(RaceVehicle *vehicle, CarState *car)
{
    CarTransmission *transmission = &car->physics.transmission;
    for (int axle = 0; axle < 2; ++axle) {
        WheelDrive *pair[2], *left, *right;
        int difference, locked, mode;
        int wheel = axle * 2;
        left = pair[0] = &car->drives[axle * 2];
        right = pair[1] = &car->drives[axle * 2 + 1];
        difference = car->wheels[wheel].speed - car->wheels[wheel + 1].speed;
        locked = 0;
        switch (transmission->differentials[axle]) {
        case DIFFERENTIAL_RIGID:
            locked = 1;
            break;
        case DIFFERENTIAL_MECHANICAL:
        case DIFFERENTIAL_HELICAL: {
            int torque = car->axleTorques[axle];
            int force;
            if (torque >= 0)
                force = mulQ12Floor(transmission->accelerationLocks[axle], torque);
            else
                force = mulQ12Floor(transmission->decelerationLocks[axle], -torque);
            torque = transmission->preloads[axle];
            if (force < torque)
                force = torque;
            if (car->axlesLocked[axle]) {
                int delta = left->result - right->result;
                int limit = force * 2;
                if (delta > limit || delta < -limit) {
                    car->axlesLocked[axle] = 0;
                } else {
                    locked = 1;
                    break;
                }
            }
            if (difference > 0) {
                left->result -= force;
                right->result += force;
            } else if (difference < 0) {
                left->result += force;
                right->result -= force;
            }
            break;
        }
        case DIFFERENTIAL_VISCOUS: {
            int amount = mulQ12Floor(difference, difference);
            if (amount > transmission->preloads[axle])
                amount = transmission->preloads[axle];
            int drag = mulQ12Floor(transmission->accelerationLocks[axle], amount);
            if (difference > 0) {
                left->result -= drag;
                right->result += drag;
            } else if (difference < 0) {
                left->result += drag;
                right->result -= drag;
            }
            break;
        }
        case DIFFERENTIAL_FREE:
        case DIFFERENTIAL_NORMAL:
        case DIFFERENTIAL_YAW:
        case DIFFERENTIAL_TORQUE:
            break;
        }

        mode = transmission->differentials[axle];
        if (locked)
            mode = DIFFERENTIAL_RIGID;
        switch (mode) {
        case DIFFERENTIAL_FREE:
            for (int side = 0; side < 2; ++side) {
                CarWheelState *state = &car->wheels[wheel + side];
                int acceleration =
                    mulShiftWide<8>(pair[side]->result, transmission->wheelScales[axle]);
                int step = mulShiftWide<16>(vehicle->timeStep, acceleration);
                int speed = state->speed + step;
                /* A brake can't make the wheel turn the other way. */
                if (pair[side]->brakeForce) {
                    if (state->speed > 0) {
                        if (speed < 0)
                            step = speed = 0;
                    } else if (state->speed < 0) {
                        if (speed > 0)
                            step = speed = 0;
                    } else {
                        step = speed = 0;
                    }
                }
                state->speed = speed;
            }
            break;
        case DIFFERENTIAL_RIGID:
            car->wheels[wheel].speed = car->wheels[wheel + 1].speed =
                mulShiftWide<12>(transmission->tireRadii[axle], car->axleSpeeds[axle]);
            car->wheels[wheel].acceleration = 0;
            break;
        default: {
            int acceleration = mulShiftWide<9>(pair[0]->result - pair[1]->result,
                                               transmission->wheelScales[axle]);
            int step = mulShiftWide<16>(vehicle->timeStep, acceleration);
            int half = difference / 2;
            half += (car->wheels[wheel].acceleration + step) / 2;
            if (difference * half < 0) {
                step = half = 0;
                if (mode == DIFFERENTIAL_MECHANICAL || mode == DIFFERENTIAL_HELICAL)
                    car->axlesLocked[axle] = 1;
            }
            car->wheels[wheel].acceleration = step;
            int mean = mulShiftWide<12>(transmission->tireRadii[axle], car->axleSpeeds[axle]);
            car->wheels[wheel].speed = mean + half;
            car->wheels[wheel + 1].speed = mean - half;
        }
        }
    }
}
