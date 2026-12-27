#include "car_setup.h"
#include "car_simulation.h"
#include "enemy_lines.h"
#include "fixed_point.h"
#include "race.h"

/* Sets a car's wrong-way warning unless a prioritized warning is already latched. */
extern "C" void setCarWrongWayWarning(CarState *car, int value, int priority)
{
    if (priority || !car->wrongWayPriority) {
        car->wrongWayWarning = value;
        car->wrongWayPriority = priority;
    }
}

/* Forwards a wrong-way warning update to the vehicle's CarState. */
extern "C" void setVehicleWrongWayWarning(RaceVehicle *vehicle, int value, int priority)
{
    setCarWrongWayWarning(&vehicle->state, value, priority);
}

/* Sets the car's control mode and resets AI driving mode to normal. */
void setCarControlMode(CarState *car, int mode)
{
    car->controlMode = mode;
    car->drivingMode = AI_MODE_NORMAL;
}

/* The computer always drives with the automatic gearbox. */
extern "C" void setCarShiftMode(CarState *car, int shiftMode)
{
    switch (car->controlMode) {
    case CONTROL_PLAYER:
        car->shiftMode = shiftMode;
        break;
    case CONTROL_AI:
        car->shiftMode = SHIFT_AUTOMATIC;
        break;
    }
}

/* Clears slip accumulators and resets grip scale to unity for all four wheels. */
extern "C" void resetWheelSlipState(CarState *car)
{
    CarWheelState *wheel = car->wheels;

    for (int i = 0; i < 4; ++i, ++wheel) {
        wheel->slipMagnitude = 0;
        wheel->lateralSlip = 0;
        wheel->unused100 = 0;
        wheel->unused63 = 0;
        wheel->gripScale = 4096;
        wheel->unused62 = 0;
    }
}

/* Clears wheel rotation, suspension, force, steering, and dust/audio motion fields. */
extern "C" void resetWheelMotionState(CarState *car)
{
    CarWheelState *wheel = car->wheels;

    for (int i = 0; i < 4; ++i, ++wheel) {
        wheel->dust = 0;
        wheel->cloudDistance = 255;
        wheel->soundLevel = 0;
        wheel->rotation = 0;
        wheel->groundSpeed = 0;
        wheel->slip = 0;
        wheel->lateralLimit = 0;
        wheel->rippleHeight = 0;
        wheel->suspensionSpeed = 0;
        wheel->springForce = 0;
        wheel->damperForce = 0;
        wheel->soundPitch = 0;
        wheel->steeringAngle = 0;
    }
}

/* Puts a standing car on its wheels. The coordinates of the course have 4 more fraction bits,
   y upwards and z backwards. */
extern "C" int placeVehicleOnCourseGround(RaceVehicle *vehicle, int section, int x, int y, int z,
                                          int heading)
{
    CarState *car = &vehicle->state;
    CarPhysics *physics = &car->physics;
    CoursePosition point;
    CourseHeightQuery ground;
    int courseX = x << 4, courseY = z << 4, courseZ = -(y << 4);
    ground.section = section;
    ground.x = courseX;
    ground.y = courseY;
    ground.z = courseZ;
    vehicle->course->querySurface(&ground);
    int height = ground.height;
    section = ground.section;
    car->position[0] = x;
    car->position[1] = y;
    car->courseSection = section;
    car->position[2] = height + physics->centerHeight;
    car->pitch = 0;
    car->roll = 0;
    car->yaw = heading;
    courseY = height << 4;
    point.x = courseX;
    point.y = courseY;
    point.z = courseZ;
    point.section = section;
    car->linePosition = (int)(vehicle->course->getDistance(&point) * 65536.0f);
    buildOrientationAxesQ12(car->axes[0], car->axes[1], car->axes[2], car->pitch, car->roll,
                            car->yaw);
    computeWheelOffsets(car);

    int i;
    for (i = 0; i < 4; ++i) {
        CarWheelState *wheel = &car->wheels[i];
        CourseHeightQuery probe;
        int probeX = (car->position[0] + wheel->offset[0]) << 4;
        int probeY = (car->position[2] + wheel->offset[2]) << 4;
        int probeZ = -((car->position[1] + wheel->offset[1]) << 4);
        int section = car->courseSection;
        probe.x = probeX;
        probe.y = probeY;
        probe.z = probeZ;
        probe.section = section;
        vehicle->course->querySurface(&probe);
        int sample = probe.height;
        if (sample != COURSE_SURFACE_NONE) {
            unsigned char surface = probe.surface;
            wheel->groundHeight = sample >> 4;
            wheel->height = sample;
            wheel->surface = surface;
            wheel->material = 0;
        } else {
            wheel->surface = SURFACE_ROAD;
            wheel->material = 0;
            wheel->groundHeight = height + wheel->offset[2];
            wheel->height = wheel->groundHeight << 4;
        }
    }
    car->lapFlags &= ~LAP_IN_PIT_LANE;
    for (i = 0; i < 4; ++i) {
        CarWheelState *wheel = &car->wheels[i];
        int axle = i >> 1;
        int load = physics->sprungWeights[axle] / 2 + physics->suspensions[axle].unsprungWeight;
        wheel->suspensionLength = physics->suspensions[axle].restLength;
        wheel->grip = wheel->load = load;
    }
    car->cornerBufferIndex = 1;
    computeCarWorldCorners(car);
    copyCurrentCornersToPrevious(car);
    updateGroundPoseFromWheels(car);
    car->pitch = car->groundPitch;
    car->roll = car->groundRoll;
    car->pitch += ATAN2_Q12(physics->axleHeights[0] - physics->axleHeights[1], physics->wheelbase);
    buildOrientationAxesQ12(car->axes[0], car->axes[1], car->axes[2], car->pitch, car->roll,
                            car->yaw);
    computeWheelOffsets(car);
    return 0;
}

/* Aligns chase-camera reference angles to the car and clears camera angular velocity. */
extern "C" void resetCarCameraState(CarState *car)
{
    car->cameraReferenceYaw = car->yaw;
    car->cameraReferencePitch = car->pitch;
    car->cameraAcceleration = 0;
    car->cameraYawRate = 0;
    car->cameraYaw = 0;
    car->cameraPitchRate = 0;
    car->cameraPitch = 0;
}

/* Zeroes vehicle velocities, forces, pedal inputs, turbo/engine state, and lock flags. */
extern "C" void resetCarDynamics(CarState *car)
{
    CarPhysics *physics = &car->physics;
    unsigned int i;

    for (i = 0; i < 4; ++i) {
        CarWheelState *wheel = &car->wheels[i];
        wheel->slipAngle = 0;
        wheel->slipStrength = 0;
        wheel->lateralForce = 0;
        wheel->drivingForce = 0;
        wheel->brakingForce = 0;
        wheel->velocityX = 0;
        wheel->velocityY = 0;
        wheel->speed = 0;
        wheel->flags = 0;
        wheel->slipGain = 4096;
    }
    for (i = 0; i < 2; ++i) {
        car->axlesLocked[i] = 0;
        if (physics->transmission.differentials[i] == DIFFERENTIAL_MECHANICAL ||
            physics->transmission.differentials[i] == DIFFERENTIAL_HELICAL)
            car->axlesLocked[i] = 1;
        car->axleSpeeds[i] = 0;
    }
    car->centerLocked = 0;
    if (physics->transmission.driveType == DRIVE_REAR_CLUTCH ||
        physics->transmission.driveType == DRIVE_REAR_CONTROLLED)
        car->centerLocked = 1;

    car->steeringAngle = 0;
    car->timeScale = 4096;
    car->steeringLimitLeft = 0;
    car->steeringLimitRight = 0;
    car->yawVelocity = 0;
    car->steeringVelocity = 0;
    car->throttleCut = 0;
    car->slipstream = 0;
    car->slipstreamBlend = 0;
    for (i = 0; i < PROXIMITY_COUNT; ++i)
        car->proximity[i] = 0;
    car->velocity[0] = 0;
    car->velocity[1] = 0;
    car->velocity[2] = 0;
    car->steeringPercent = 0;
    car->throttleInput = 0;
    car->throttleDemand = 0;
    car->brakeInput = 0;
    for (i = 0; i < 4; ++i)
        car->wheels[i].brakeInput = 0;

    car->fullThrottleLatch = 0;
    car->shortLookahead = 0;
    car->launchThrottleActive = 0;
    car->smoothedBoost = 0;
    car->boostGain = 0;
    car->turboRpms[1] = 0;
    car->turboRpms[0] = 0;
    car->peakTurboRpm = 0;
    car->engineTorque = 0;
    car->engineDrag = 0;
    car->revLimiterActive = 0;
    car->penaltyFlags = 0;
    car->unused983 = 0;
    car->displayedSpeed = 0;
    car->lapTopSpeed = 0;
    car->boostRelease = -1;
    setCarGear(car, 1);

    car->rpm = 0;
    car->wallContactMask = 0;
    car->impactTimer = 0;
    car->impactStrength = 0;
    car->heldImpact = 0;
    car->airborne = 0;
    car->largeMotor = 0;
    car->smallMotor = 0;
    car->unused1084 = 0;
    car->boostLevel = 0;
    car->engineLevel = 128;
    car->exhaustLevel = 128;
    resetWheelMotionState(car);

    car->speed = 0;
    car->lateralSpeed = 0;
    car->driveState = DRIVE_DISENGAGED;
    car->clutchEngagement = 0;
    car->engineSpeed = 0;
    car->pitchVelocity = 0;
    car->rollVelocity = 0;
    car->compressionMask = 0;
    car->collisionFlags = 0;
    car->shiftTimer = 0;
    if (car->drivingMode || !car->shiftMode)
        car->shiftTimer = FRAME_RATE / 5;
    car->aeroDownforces[0] = 0;
    car->aeroDownforces[1] = 0;
    car->accelerations[0] = 0;
    car->accelerations[1] = 0;
    car->lateralLoad = 0;
    car->countersteer = 0;
    car->longitudinalForceAdjustment = 0;
    car->lateralForceAdjustment = 0;
    car->driveForce = 0;
    for (i = 0; i < 2; ++i)
        car->wallDirection[i] = 0;
    car->contactCorner = 0;
    car->wallSlideSpeed = 0;
    car->wallImpact = 0;
    for (i = 0; i < 2; ++i)
        car->overlapCorrection[i] = 0;
}

/* Initializes forward velocity (speed in km/h), gear, engine/turbo RPM, clutch, and wheel speeds. */
extern "C" void initializeCarSpeedAndDrivetrain(CarState *car, int speed)
{
    CarPhysics *physics = &car->physics;
    int velocity = speed * KMH;
    unsigned int i;
    car->yawVelocity = 0;
    for (i = 0; i < 3; i++)
        car->velocity[i] = fixedMulQ12(car->axes[0][i], velocity);
    car->lapTopSpeed = car->displayedSpeed = speed * 100;
    setCarGear(car, selectGearForSpeed(car, velocity));
    car->engineSpeed = fixedMulQ12(physics->transmission.wheelRatios[car->gear], velocity);
    if (car->engineSpeed < RPM(physics->engine.minimumRpm))
        car->engineSpeed = RPM(physics->engine.minimumRpm);
    else if (car->engineSpeed > RPM(physics->engine.maximumRpm))
        car->engineSpeed = RPM(physics->engine.maximumRpm);
    car->rpm = car->engineSpeed * 60 / 4096;
    if (physics->engine.boostLimit) {
        car->turboRpms[0] = car->rpm;
        if (physics->engine.boostPeaks[1])
            car->turboRpms[1] = car->rpm;
        car->smoothedBoost = evaluateTurboBoostClamped(&physics->engine, car->rpm, car->rpm);
        car->boostGain = 4096;
        car->peakTurboRpm = car->rpm;
        car->boostRelease = 0;
    }
    car->driveState = DRIVE_ENGAGED;
    car->clutchEngagement = 4096;
    car->speed = velocity;
    car->lateralSpeed = 0;
    for (i = 0; i < 4; i++) {
        CarWheelState *wheel = &car->wheels[i];
        wheel->speed = velocity;
        wheel->velocityX = velocity;
    }
    for (i = 0; i < 2; i++)
        car->axleSpeeds[i] = fixedMulQ12(car->physics.transmission.inverseTireRadii[i], velocity);
}

/* Builds car physics and AI settings, places the vehicle on course, and sets starting lap/speed. */
extern "C" int initializeRaceVehicle(RaceVehicle *vehicle, CarSpec *spec, int section, int x,
                                     int y, int z, int heading, int controlMode, int shiftMode,
                                     int disabled, int options, int index, int,
                                     RaceSimulation *race, RaceContext *context)
{
    CarState *car = &vehicle->state;
    CarPhysics *physics = &car->physics;
    AiDriverSettings *settings = &car->aiSettings;
    int count = RACE_SECTORS - 1;
    int i = 0;

    vehicle->race = race;
    vehicle->context = context;
    vehicle->course = context->course;
    vehicle->input = context->entries->cars[index]->input;
    car->disabled = disabled;
    car->carIndex = index;
    setCarControlMode(car, controlMode);
    int result = buildCarPhysicsFromSpec(physics, spec, car->controlMode, 0, options,
                                         &vehicle->race->settings);
    int gripGroup = physics->gripGroup;
    loadAiDriverSettings(settings, gripGroup);
    applyAiDriverSettings(settings, gripGroup, &vehicle->race->settings);
    computeCarPeakGripForce(physics, settings);
    setCarShiftMode(car, shiftMode);
    car->lapFlags = 0;
    placeVehicleOnCourseGround(vehicle, section, x, y, z, heading);
    resetCarCameraState(car);
    resetCarDynamics(car);
    resetWheelSlipState(car);
    updateVehicleTimeStep(vehicle);
    /* A car between the last split and the line has yet to begin its first lap. */
    car->sector = count;
    for (; i < count; ++i) {
        if (car->linePosition < getSectorDistance(race, i)) {
            car->sector = i;
            break;
        }
    }
    if (car->sector == count) {
        car->sector = 0;
        car->lap = 0;
    } else {
        car->lap = 1;
    }
    car->recoveryState = RECOVERY_NONE;
    car->countdownActive = 0;
    car->finished = 0;
    car->lapStartTime = 0;
    vehicle->state.dustTotal = 0;
    car->wrongWayWarning = 0;
    car->wrongWayPriority = 0;
    car->startDelay = 0;
    car->segmentSpeed = physics->topSpeed;
    car->nextSegmentSpeed = physics->topSpeed;
    car->racePosition = index + 1;
    car->unused974 = 0;
    RaceSimulation *simulation = vehicle->race;
    setCarCourseLine(simulation, car, selectAvailableCourseLine(simulation, LINE_ATTACK));
    if (vehicle->race->settings.startSpeed)
        initializeCarSpeedAndDrivetrain(car, vehicle->race->settings.startSpeed);
    return result;
}
