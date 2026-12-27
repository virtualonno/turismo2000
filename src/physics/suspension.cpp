#include "car_simulation.h"
#include "environment.h"
#include "race_course.h"

enum PitLiftMode { PIT_LIFT_DOWN, PIT_LIFT_LOWERING, PIT_LIFT_UP };

/* The body turns at most a quarter turn a second, with 4 more fraction bits, and leans at
   most 45 degrees. */
enum { MAXIMUM_BODY_VELOCITY = DEGREES(90) << 4, MAXIMUM_LEAN = DEGREES(45) };

/* Evaluates a 2D sine-plus-cosine surface ripple wave at course coordinates (x, y). */
int sampleSurfaceWave(int x, int y, short scale)
{
    x = ((long)scale * x) >> 12;
    y = ((long)scale * y) >> 12;
    return g_sineTable[x & 4095] + g_cosineTable[y & 4095];
}

/* Queries course height, surface material, and ripple displacement under each wheel. */
void updateWheelSurfaces(RaceVehicle *vehicle)
{
    CarState *car = &vehicle->state;
    CourseHeightQuery *probes = vehicle->probes;
    car->courseSection = probes[0].section;
    CourseHeightQuery *probe = probes;
    for (int i = 0; i < 4; i++, probe++) {
        CarWheelState *wheel = &car->wheels[i];
        int x = (vehicle->state.position[0] + wheel->offset[0]) << 4;
        int y = (vehicle->state.position[1] + wheel->offset[1]) << 4;
        int z = (vehicle->state.position[2] + wheel->offset[2]) << 4;
        probe->x = x;
        probe->y = z;
        probe->z = -y;
        probe->section = car->courseSection;
        vehicle->course->querySurface(probe);

        int height = probe->height;
        if (height != COURSE_SURFACE_NONE) {
            wheel->groundHeight = (height + wheel->height) >> 5;
            wheel->height = height;
            wheel->surface = probe->surface;
            wheel->material = probe->material;
            int amplitude = g_surfaceWaveAmplitude[wheel->surface];
            if (amplitude) {
                int ripple = sampleSurfaceWave(x, y, g_surfaceWaveFrequency[wheel->surface]);
                if (g_surfaceWaveScaleFlags[wheel->surface])
                    ripple = mulShift<12>(ripple, wheel->groundSpeed);
                wheel->rippleHeight = (ripple * amplitude) >> 12;
            } else {
                wheel->rippleHeight = 0;
            }
        } else {
            wheel->rippleHeight = 0;
        }
    }
    car->lapFlags &= ~LAP_IN_PIT_LANE;
}

/* Evaluates the square-root bound or rebound damper curve for a clamped suspension velocity. */
int computeDamperForce(const CarSuspension *spec, int speed)
{
    if (speed < 0) {
        if (speed < -4096)
            speed = -4096;
        int scale = spec->bound.scale;
        int delta = -speed - spec->bound.offset;
        int root = (int)(sqrtf(delta / 4096.0f) * 4096.0f);
        return spec->bound.base + mulShiftWide<12>(scale, root);
    } else {
        if (speed > 4096)
            speed = 4096;
        int base = -spec->rebound.base;
        int scale = spec->rebound.scale;
        int delta = speed - spec->rebound.offset;
        int root = (int)(sqrtf(delta / 4096.0f) * 4096.0f);
        return base - mulShiftWide<12>(scale, root);
    }
}

/* Computes spring, bump-stop, damper, and tire vertical load for one wheel. */
int updateWheelSuspensionForce(const CarState *car, CarWheelState *wheel, int length,
                               const CarSuspension *spec, int)
{
    if (length > spec->maximumLength) {
        wheel->suspensionLength = spec->maximumLength;
        wheel->load = 0;
        int spring = -spec->unsprungWeight;
        wheel->springForce = spring;
        wheel->damperForce = 0;
        return spring;
    }

    int compression = length;
    if (compression < spec->minimumLength)
        compression = spec->minimumLength;
    int spring = -mulShift<12>(compression, spec->springRate);
    if (compression < spec->bumpStart) {
        short depth = spec->bumpStart - compression;
        spring += (int)((long)((depth * depth) >> 12) * spec->bumpRate >> 12);
    }

    /* Damping uses the unclamped travel, but the next sample starts at the stop. */
    int speed = mulShiftWide<12>(car->inverseTimeStep, length - wheel->suspensionLength);
    int sum = speed + wheel->suspensionSpeed;
    wheel->suspensionSpeed = speed;
    int damper = computeDamperForce(spec, sum / 2);
    wheel->suspensionLength = compression;
    wheel->springForce = spring;
    wheel->damperForce = damper;
    int force = spring + damper;
    wheel->load = force + spec->unsprungWeight;
    if (wheel->load < 0)
        wheel->load = 0;
    return force;
}

/* Computes signed quadratic anti-roll bar transfer force from left-right travel difference. */
int computeAntiRollForce(CarState *, const CarWheelState *left, const CarWheelState *right,
                         const CarSuspension *spec)
{
    int diff = left->suspensionLength - right->suspensionLength;
    if (diff >= 0)
        return (long)spec->antiRoll * ((diff * diff) >> 12) >> 12;
    return -(int)((long)spec->antiRoll * ((diff * diff) >> 12) >> 12);
}

/* Derives each wheel's Q12 spring length from body height, ground height, and ride offset. */
void computeSuspensionLengths(CarState *car, const CarPhysics *physics, int scale)
{
    int limit[4];
    int front = physics->transmission.tireRadii[0];
    limit[0] = limit[1] = physics->suspensions[0].rideOffset - front;
    int rear = physics->transmission.tireRadii[1];
    limit[2] = limit[3] = physics->suspensions[1].rideOffset - rear;
    int z = car->position[2];
    for (int i = 0; i < 4; i++) {
        const CarWheelState *wheel = &car->wheels[i];
        int height = z + wheel->offset[2] - wheel->groundHeight - wheel->rippleHeight;
        car->springLengths[i] = mulShift<12>(height, scale) + limit[i];
    }
}

/* Sets a 4-bit mask of wheels compressed past their minimum suspension travel. */
int getBottomedWheelMask(const CarState *car, const CarPhysics *physics, int mask)
{
    int bit = 1;
    for (int i = 0; i < 4; i++) {
        if (car->springLengths[i] < physics->suspensions[i >> 1].minimumLength)
            mask |= bit;
        bit <<= 1;
    }
    return mask;
}

/* How high the car stands above the ground in the pit, FRAMES after the start of the stop. */
int evaluatePitLift(int frames, int *mode)
{
    const int height = 1228;            /* 30 cm */
    if (frames >= 5 * FRAME_RATE - FRAME_RATE / 2) {
        *mode = PIT_LIFT_LOWERING;
        return (5 * FRAME_RATE - frames) * height / (FRAME_RATE / 2);
    }
    if (frames >= FRAME_RATE / 2) {
        *mode = PIT_LIFT_UP;
        return height;
    }
    *mode = PIT_LIFT_DOWN;
    return 0;
}

/* Lifts the body to at least center[2] + offset and zeroes vertical and lean velocities. */
int raiseCarToHeight(CarState *car, int offset)
{
    int limit = car->center[2] + offset;

    if (limit < car->position[2])
        return 0;
    car->position[2] = limit;
    car->pitch = car->roll = car->pitchVelocity = car->rollVelocity = 0;
    car->velocity[2] = 0;
    return 1;
}

/* Updates suspension tilt scale, spring lengths, and bottomed-wheel mask for active cars. */
void updateSuspensionLengths(CarState *car)
{
    const CarPhysics *physics = &car->physics;

    if (car->drivingMode != AI_MODE_STOPPED) {
        car->suspensionScale = (car->groundAxes[2][2] << 12) / car->axes[2][2];
        computeSuspensionLengths(car, physics, car->suspensionScale);
        car->compressionMask = getBottomedWheelMask(car, physics, 0);
    }
}

/* Combines wheel spring/damper forces, anti-roll, aero downforce, and weight transfer. */
void updateSuspensionForces(CarState *car)
{
    const CarPhysics *physics = &car->physics;
    if (car->drivingMode == AI_MODE_STOPPED)
        return;

    int i;
    for (i = 0; i < 4; i++)
        updateWheelSuspensionForce(car, &car->wheels[i], car->springLengths[i],
                                   &physics->suspensions[i >> 1], i);

    int front =
        computeAntiRollForce(car, &car->wheels[0], &car->wheels[1], &physics->suspensions[0]);
    int rear =
        computeAntiRollForce(car, &car->wheels[2], &car->wheels[3], &physics->suspensions[1]);
    int lateral = mulShift<12>(physics->lateralTransfer, -car->accelerations[1]);
    int collision = car->longitudinalForceAdjustment;
    int longitudinal =
        mulShift<12>(physics->longitudinalTransfer, car->driveForce - collision);
    car->springForces[0] =
        car->wheels[0].springForce - front - car->aeroDownforces[0] / 2 + longitudinal + lateral;
    car->springForces[1] =
        car->wheels[1].springForce + front - car->aeroDownforces[0] / 2 + longitudinal - lateral;
    car->springForces[2] =
        car->wheels[2].springForce - rear - car->aeroDownforces[1] / 2 - longitudinal + lateral;
    car->springForces[3] =
        car->wheels[3].springForce + rear - car->aeroDownforces[1] / 2 - longitudinal - lateral;
    for (i = 0; i < 4; i++)
        car->damperForces[i] = car->wheels[i].damperForce;
}

/* Pit-lift hook; always returns 0 in this demo build. */
extern "C" int applyPitLift(RaceVehicle *, CarState *)
{
    return 0;
}

/* Integrates pitch, roll, airborne state, orientation axes, and sprung vertical velocity. */
void integrateBodyMotion(RaceVehicle *vehicle)
{
    CarState *car = &vehicle->state;
    const CarPhysics *physics = &car->physics;
    if (car->drivingMode == AI_MODE_STOPPED || applyPitLift(vehicle, car))
        return;

    car->pitchVelocity += mulShift<16>(
        vehicle->timeStep,
        mulShift<12>(car->springForces[0] + car->springForces[1], physics->pitchGains[0]) -
            mulShift<12>(car->springForces[2] + car->springForces[3], physics->pitchGains[1]));
    int next = car->pitchVelocity + mulShift<16>(
        vehicle->timeStep,
        mulShift<12>(car->damperForces[0] + car->damperForces[1], physics->pitchGains[0]) -
            mulShift<12>(car->damperForces[2] + car->damperForces[3], physics->pitchGains[1]));
    if ((car->pitchVelocity > 0 && next < 0) || (car->pitchVelocity < 0 && next > 0)) {
        car->pitchVelocity = 0;
    } else {
        if (next > MAXIMUM_BODY_VELOCITY - 1)
            next = MAXIMUM_BODY_VELOCITY - 1;
        else if (next < -MAXIMUM_BODY_VELOCITY)
            next = -MAXIMUM_BODY_VELOCITY;
        car->pitchVelocity = next;
    }

    car->pitch += mulShiftWide<20>(vehicle->timeStep, car->pitchVelocity);
    if (car->pitch < -MAXIMUM_LEAN) {
        car->pitchVelocity = 0;
        car->pitch = -MAXIMUM_LEAN;
    } else if (car->pitch > MAXIMUM_LEAN) {
        car->pitchVelocity = 0;
        car->pitch = MAXIMUM_LEAN;
    }

    car->rollVelocity += mulShift<16>(
        vehicle->timeStep,
        mulShift<12>(car->springForces[0] - car->springForces[1], physics->rollGains[0]) +
            mulShift<12>(car->springForces[2] - car->springForces[3], physics->rollGains[1]));
    /* Roll damping uses the pitch factors, unlike the roll spring above. */
    next = car->rollVelocity + mulShift<16>(
        vehicle->timeStep,
        mulShift<12>(car->damperForces[0] - car->damperForces[1], physics->pitchGains[0]) +
            mulShift<12>(car->damperForces[2] - car->damperForces[3], physics->pitchGains[1]));
    if ((car->rollVelocity > 0 && next < 0) || (car->rollVelocity < 0 && next > 0)) {
        car->rollVelocity = 0;
    } else {
        if (next > MAXIMUM_BODY_VELOCITY - 1)
            next = MAXIMUM_BODY_VELOCITY - 1;
        else if (next < -MAXIMUM_BODY_VELOCITY)
            next = -MAXIMUM_BODY_VELOCITY;
        car->rollVelocity = next;
    }

    car->roll += mulShiftWide<20>(vehicle->timeStep, car->rollVelocity);
    if (car->roll < -MAXIMUM_LEAN) {
        car->rollVelocity = 0;
        car->roll = -MAXIMUM_LEAN;
    } else if (car->roll > MAXIMUM_LEAN) {
        car->rollVelocity = 0;
        car->roll = MAXIMUM_LEAN;
    }

    int load = car->wheels[0].load + car->wheels[1].load + car->wheels[2].load +
               car->wheels[3].load;
    if (!car->airborne) {
        if (load == 0)
            car->airborne = 1;
    } else if (load != 0) {
        car->airborne = 0;
    }

    buildOrientationAxesQ12(car->axes[0], car->axes[1], car->axes[2], car->pitch, car->roll,
                            car->yaw);
    int dv = mulShiftWide<12>(car->springForces[0] + car->springForces[1] + car->springForces[2] +
                                  car->springForces[3],
                              physics->inverseSprungMass);
    dv = mulShift<16>(vehicle->timeStep, dv);
    for (int i = 0; i < 3; i++) {
        int component = car->velocity[i];
        component += mulShift<12>(car->axes[2][i], dv);
        car->velocity[i] = component;
    }
    car->velocity[2] -= (vehicle->timeStep * GRAVITY) >> 16;
    int vz = car->velocity[2];

    int damping = mulShiftWide<12>(car->damperForces[0] + car->damperForces[1] +
                                       car->damperForces[2] + car->damperForces[3],
                                   physics->inverseSprungMass);
    damping = mulShift<16>(vehicle->timeStep, damping);
    for (int j = 0; j < 3; j++) {
        int component = car->velocity[j];
        component += mulShift<12>(car->axes[2][j], damping);
        car->velocity[j] = component;
    }
    if ((car->velocity[2] ^ vz) < 0)
        car->velocity[2] = 0;
}

/* Lifts and tilts the body until no suspension is shorter than it can be, and lets the car
   sink no faster than the ground falls away under it. */
extern "C" void correctExcessiveCompression(CarState *car)
{
    const CarPhysics *physics = &car->physics;
    if (car->drivingMode == AI_MODE_STOPPED || !car->compressionMask)
        return;

    computeWheelVerticalOffsets(car);
    computeSuspensionLengths(car, physics, car->suspensionScale);
    /* Keep the previous four contacts in the high nibble. */
    car->compressionMask = getBottomedWheelMask(car, physics, car->compressionMask << 4);
    if (car->compressionMask & 15) {
        short depth[4];
        short lift = 0;
        for (int i = 0; i < 4; i++) {
            depth[i] = physics->suspensions[i >> 1].minimumLength - car->springLengths[i];
            if (depth[i] < 0)
                depth[i] = 0;
        }

        short front = (depth[0] + depth[1]) / 2;
        short rear = (depth[2] + depth[3]) / 2;
        short left = depth[0] + mulShift<12>(depth[2] - depth[0], physics->rearWeight);
        short right = depth[1] + mulShift<12>(depth[3] - depth[1], physics->rearWeight);
        if (left || right) {
            if (left > right) {
                car->roll += ATAN2_Q12_BY_PI(left - right, physics->track, 3.1415927f);
                lift = right / 2;
            } else if (left < right) {
                car->roll += ATAN2_Q12_BY_PI(left - right, physics->track, 3.1415927f);
                lift = left / 2;
            } else {
                lift = left / 2;
            }
        }
        if (front || rear) {
            short pitchLift;
            if (front > rear) {
                car->pitch += ATAN2_Q12_BY_PI(front - rear, physics->wheelbase, 3.1415927f);
                pitchLift = rear / 2;
            } else if (front < rear) {
                car->pitch += ATAN2_Q12_BY_PI(front - rear, physics->wheelbase, 3.1415927f);
                pitchLift = front / 2;
            } else {
                pitchLift = front / 2;
            }
            lift += pitchLift;
        }
        car->position[2] += lift;
    }

    buildOrientationAxesQ12(car->axes[0], car->axes[1], car->axes[2], car->pitch, car->roll,
                            car->yaw);
    /* Project velocity onto the ground. Only the first dot product uses a wide multiply. */
    int y = 0, x = 0;
    for (int i = 0; i < 3; i++) {
        int v = car->velocity[i];
        x += ((long)car->groundAxes[0][i] * v) >> 12;
        y += (car->groundAxes[1][i] * v) >> 12;
    }
    int vz = mulShift<12>(x, car->groundAxes[0][2]) + mulShift<12>(y, car->groundAxes[1][2]);
    if (vz > 0)
        vz = 0;
    if (car->velocity[2] < vz)
        car->velocity[2] = vz;
}
