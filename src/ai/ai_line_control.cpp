#include "car_simulation.h"
#include "enemy_lines.h"
#include "race_simulation.h"

/* Controls AI course-line selection, target speed, steering, and throttle. */

/* Whether a car may change its line. */
enum LineRule {
    RULE_FREE,
    RULE_KEEP_BEFORE_BRAKING, RULE_KEEP_WHILE_BRAKING,
    RULE_NOT_TO_LEFT, RULE_NOT_TO_RIGHT,        /* towards the outside of a curve */
    RULE_KEEP_IN_CURVE
};

/* Where a distance lies among the points of a line. */
enum AiSegmentResult {
    AI_SEGMENT_NONE,
    AI_SEGMENT_BEFORE_FIRST,
    AI_SEGMENT_AFTER_LAST,
    AI_SEGMENT_INTERIOR
};

/* Returns the fixed demo lap limit. */
static inline int lapLimit(const RaceSimulation *)
{
    return 2;
}

/* Checks lap, course position, and timeout conditions for race completion. */
int hasCarFinished(RaceSimulation *race, int index)
{
    CarState *car = &race->vehicles[index].getState();
    if (!lapLimit(race))
        return 0;
    if (car->lapFlags & LAP_BEFORE_START)
        return 0;
    int timedOut = race->timeLimited && race->clock > (unsigned int)(2 * 60 * 60 * CLOCK_SECOND);
    if (timedOut)
        return 1;
    int laps = lapLimit(race);
    if (car->linePosition < getCourseLengthFixed(race) / 2)
        ++laps;
    return car->lap >= laps;
}

/* Interpolates the AI lookahead distance from vehicle speed. */
int interpolateLookahead(AiDriverSettings *settings, int speed)
{
    if (speed <= 0)
        return settings->minimumLookahead;
    int t = ((long)settings->lookaheadScale * speed) >> 12;
    if (t >= 4096)
        return settings->maximumLookahead;
    return settings->minimumLookahead +
           (int)(((long)t * (settings->maximumLookahead - settings->minimumLookahead)) >> 12);
}

/* Computes a grip- and curvature-limited target speed for a line point. */
int computeCornerTargetSpeed(RaceSimulation *race, CarState *car, int index)
{
    CarPhysics *physics = &car->physics;
    EnemyLinePoint *points = race->enemyLines->lines[car->line]->points;
    int factor = physics->surfaceGrips[points[index].surface] * physics->peakGripForce >> 8;
    int grip;

    /* A curve that is banked to its inside can be driven faster. */
    if (points[index].radius >= 0) {
        grip = (long)points[index].radius * factor >> 12;
        if (points[index].roll < 0)
            grip = ((long)grip << 12) / (4096 + g_sineTable[points[index].roll & 4095]);
    } else {
        grip = (long)-points[index].radius * factor >> 12;
        if (points[index].roll > 0)
            grip = ((long)grip << 12) / (4096 - g_sineTable[points[index].roll & 4095]);
    }
    AiDriverSettings *params = &car->aiSettings;
    int speed =
        ((long)params->speedScale * (int)(sqrtf(grip * (1.0f / 4096.0f)) * 4096.0f) >> 12) +
        params->speedBias;
    if (speed > physics->topSpeed)
        speed = physics->topSpeed;
    else if (speed < 20 * KMH)
        speed = 20 * KMH;
    return speed;
}

/* Updates current and upcoming line segments and their target speeds. */
void updateLineTargetSpeed(RaceSimulation *race, CarState *car)
{
    CarPhysics *physics = &car->physics;
    EnemyLine *line = race->enemyLines->lines[car->line];
    int count = line->pointCount;
    EnemyLinePoint *points = line->points;
    car->segment = car->nextSegment;
    car->segmentSpeed = car->nextSegmentSpeed;
    if (car->lineIndex != count)
        car->nextSegment = points[car->lineIndex].segment;
    else
        car->nextSegment = points[count - 1].segment;
    switch (car->nextSegment) {
    case SEGMENT_STRAIGHT:
        car->nextSegmentSpeed = physics->topSpeed;
        break;
    case SEGMENT_LEFT_CURVE:
    case SEGMENT_RIGHT_CURVE:
        int index = car->lineIndex;
        if (index == count)
            index = count - 1;
        car->nextSegmentSpeed = computeCornerTargetSpeed(race, car, index);
        break;
    }
}

/* Finds the line segment containing a course distance from a nearby index. */
extern "C" int findLineSegment(RaceSimulation *race, int kind, int start, int distance, int *next,
                               int *previous)
{
    EnemyLine *line = race->enemyLines->lines[kind];
    EnemyLinePoint *points = line->points;
    int count = line->pointCount;

    if (distance < points[0].distance) {
        *previous = count - 1;
        *next = 0;
        return AI_SEGMENT_BEFORE_FIRST;
    }
    if (distance >= points[count - 1].distance) {
        *previous = count - 1;
        *next = 0;
        return AI_SEGMENT_AFTER_LAST;
    }

    /* Search alternately ahead and behind the last known index. */
    for (int i = 0; i <= count; i++) {
        if ((i & 1) == 0)
            start -= i;
        else
            start += i;
        int nextIndex = start;
        if (nextIndex < 0)
            nextIndex += count;
        else if (nextIndex >= count)
            nextIndex -= count;
        if (!nextIndex)
            continue;
        int previousIndex = nextIndex - 1;
        if (previousIndex < 0)
            previousIndex += count;
        if (distance >= points[previousIndex].distance && distance < points[nextIndex].distance) {
            *previous = previousIndex;
            *next = nextIndex;
            return AI_SEGMENT_INTERIOR;
        }
    }
    return AI_SEGMENT_NONE;
}

/* Interpolates a point on a course line, including circular curve geometry. */
extern "C" int interpolateCourseLinePosition(RaceSimulation *race, int kind, int start,
                                             int distance, int *outX, int *outY)
{
    int length = getCourseLengthFixed(race);
    EnemyLine *line = race->enemyLines->lines[kind];
    EnemyLinePoint *points = line->points;
    int next = 0, previous = 0;
    int offset, span;

    if (distance < 0)
        distance += length;
    else if (distance >= length)
        distance -= length;

    switch (findLineSegment(race, kind, start, distance, &next, &previous)) {
    case AI_SEGMENT_BEFORE_FIRST:
        offset = distance + length - points[previous].distance;
        span = points[next].distance + length - points[previous].distance;
        break;
    case AI_SEGMENT_AFTER_LAST:
        offset = distance - points[previous].distance;
        span = points[next].distance + length - points[previous].distance;
        break;
    case AI_SEGMENT_INTERIOR:
        offset = distance - points[previous].distance;
        span = points[next].distance - points[previous].distance;
        break;
    default:
        return 0;
    }

    int t = ((long)offset << 12) / span;
    int x = points[previous].x, y = points[previous].y;
    int x2 = points[next].x, y2 = points[next].y;
    if (!points[previous].curve) {
        int dx = x2 - x, dy = y2 - y;
        *outX = mulShiftWide<12>(t, dx) + x;
        *outY = mulShiftWide<12>(t, dy) + y;
    } else {
        int radius = points[previous].radius;
        int heading = points[previous].heading;
        int sine = -g_sineTable[heading & 4095];
        int cosine = g_cosineTable[heading & 4095];
        int cx = x - mulShiftWide<12>(cosine, radius);
        int cy = y + mulShiftWide<12>(sine, radius);
        int a = ATAN2_Q12(cx - x, y - cy);
        int b = ATAN2_Q12(cx - x2, y2 - cy);
        if (radius > 0) {
            if (b < a)
                b += 4096;
        } else {
            if (a < b)
                a += 4096;
            radius = -radius;
        }
        int angle = a + mulShift<12>(t, b - a);
        *outX = cx - mulShiftWide<12>(g_sineTable[angle & 4095], radius);
        *outY = cy + mulShiftWide<12>(g_cosineTable[angle & 4095], radius);
    }
    return 1;
}

/* Reports whether the emergency line reverses the passing sides at a distance. */
int arePassingSidesSwapped(RaceSimulation *race, int start, int distance)
{
    EnemyLine *line = race->enemyLines->lines[LINE_EMERGENCY];
    int next, previous;
    if (!line)
        return 0;
    if (start > line->pointCount)
        start = 0;
    if (!findLineSegment(race, LINE_EMERGENCY, start, distance, &next, &previous))
        return 0;
    return race->enemyLines->lines[LINE_EMERGENCY]->points[previous].curve != 0;
}

/* Interpolates a point on the pit line within its supported distance range. */
extern "C" int interpolatePitLinePosition(RaceSimulation *race, int kind, int, int distance,
                                          int *outX, int *outY)
{
    int length = getCourseLengthFixed(race);
    EnemyLine *line = race->enemyLines->lines[kind];
    int count = line->pointCount;
    EnemyLinePoint *points = line->points;
    int next = 0, previous = 0, t = 0;

    if (distance < 0)
        distance += length;
    else if (distance >= length)
        distance -= length;
    if (distance < length / 2)
        distance += length;
    if (distance < points[0].distance)
        return 0;
    if (distance >= points[count - 1].distance)
        return 0;

    for (int i = 0; i < count - 1; i++) {
        previous = i;
        next = i + 1;
        if (distance >= points[previous].distance && distance < points[next].distance) {
            t = ((long)(distance - points[previous].distance) << 12) /
                (points[next].distance - points[previous].distance);
            break;
        }
    }
    int x = points[previous].x, y = points[previous].y;
    int dx = points[next].x - x, dy = points[next].y - y;
    *outX = mulShiftWide<12>(t, dx) + x;
    *outY = mulShiftWide<12>(t, dy) + y;
    return 1;
}

/* Synchronizes a car's line index, segment, and target speed with its position. */
extern "C" void syncCarCourseLine(RaceSimulation *race, CarState *car)
{
    CarPhysics *physics = &car->physics;
    if (!race->enemyLines)
        return;
    EnemyLine *line = race->enemyLines->lines[car->line];
    int count = line->pointCount;
    EnemyLinePoint *points = line->points;
    int position = car->linePosition;
    car->lineIndex = count;
    for (int i = 0; i < count; ++i) {
        if (position < points[i].distance) {
            car->lineIndex = i;
            break;
        }
    }
    int previous = car->lineIndex + count - 1;
    while (previous >= count)
        previous -= count;
    car->nextSegment = points[previous].segment;
    if (!car->nextSegment)
        car->nextSegmentSpeed = physics->topSpeed;
    else
        car->nextSegmentSpeed = computeCornerTargetSpeed(race, car, previous);
    updateLineTargetSpeed(race, car);
}

/* Updates braking state, line-change rules, and throttle scale from the next segment. */
extern "C" int updateAiBrakingAndThrottleScale(RaceSimulation *race, CarState *car, int, int *rule)
{
    int scale = 4096;
    *rule = RULE_FREE;
    if (car->line == LINE_PIT_STOP)
        return 4096;

    EnemyLine *line = race->enemyLines->lines[car->line];
    int count = line->pointCount;
    EnemyLinePoint *points = line->points;
    int length = getCourseLengthFixed(race);
    CarPhysics *physics = &car->physics;

    /* The last index wraps only once the car is back in the first half of the lap. */
    if (car->lineIndex == count && car->linePosition < length / 2) {
        car->lineIndex = 0;
        updateLineTargetSpeed(race, car);
    } else if (car->lineIndex < count && car->linePosition >= points[car->lineIndex].distance) {
        ++car->lineIndex;
        updateLineTargetSpeed(race, car);
    }

    if (car->segment == SEGMENT_BRAKING || car->segment == SEGMENT_BRAKING_IN_CURVE) {
        *rule = RULE_KEEP_WHILE_BRAKING;
    } else if (car->nextSegment && car->speed > car->nextSegmentSpeed) {
        int sum = car->speed + car->nextSegmentSpeed, diff = car->speed - car->nextSegmentSpeed;
        EnemyLinePoint *entry = &points[car->lineIndex];
        int grip = physics->inverseGrip / 2;
        int factor = physics->inverseSurfaceGrips[entry->surface];
        grip = (grip * factor) >> 8;
        int limit = physics->brakingDistanceScale;
        if (grip > limit)
            limit = grip;
        limit = ((4096 - g_sineTable[entry->pitch & 4095]) * limit) >> 12;
        int delta = mulQ12Floor(sum, diff);
        int braking = mulQ12Floor(delta, limit);
        if (car->throttleCut)
            braking += (car->throttleCut * (20 << 12)) >> 12;
        int distance =
            approximateDistance2D(entry->x - car->position[0], entry->y - car->position[1]);
        if (braking < distance) {
            if (car->aiSettings.brakingScale > 4096) {
                int margin = mulQ12Floor(braking, car->aiSettings.brakingScale - 4096);
                int extra = distance - braking;
                if (extra < margin + (50 << 12))
                    *rule = RULE_KEEP_BEFORE_BRAKING;
                if (extra < margin)
                    scale = fixedDivQ12(extra, margin);
            }
        } else {
            if (!car->segment)
                car->segment = SEGMENT_BRAKING;
            else
                car->segment = SEGMENT_BRAKING_IN_CURVE;
            *rule = RULE_KEEP_WHILE_BRAKING;
        }
    }
    return scale;
}

/* Selects a car's course line and resynchronizes its line state. */
extern "C" void setCarCourseLine(RaceSimulation *race, CarState *car, int line)
{
    car->line = line;
    syncCarCourseLine(race, car);
}

/* Returns the available line immediately left of the current line. */
extern "C" int selectLineLeftOf(RaceSimulation *race, int line)
{
    if (line == LINE_RIGHT || line == LINE_ATTACK) {
        if (race->enemyLines->lines[LINE_LEFT])
            return LINE_LEFT;
    }
    return -1;
}

/* Returns the available line immediately right of the current line. */
int selectLineRightOf(RaceSimulation *race, int line)
{
    if (line == LINE_LEFT || line == LINE_ATTACK) {
        if (race->enemyLines->lines[LINE_RIGHT])
            return LINE_RIGHT;
    }
    return -1;
}

/* Chooses the left passing line, accounting for emergency-line side swapping. */
int selectLeftPassingLine(RaceSimulation *race, int line, int index, int distance)
{
    if (!arePassingSidesSwapped(race, index, distance))
        return selectLineLeftOf(race, line);
    return selectLineRightOf(race, line);
}

/* Chooses the right passing line, accounting for emergency-line side swapping. */
int selectRightPassingLine(RaceSimulation *race, int line, int index, int distance)
{
    if (!arePassingSidesSwapped(race, index, distance))
        return selectLineRightOf(race, line);
    return selectLineLeftOf(race, line);
}

/* Chooses the attack line for returning from a passing line. */
int selectReturnLine(RaceSimulation *race, int line)
{
    if (line == LINE_ATTACK)
        return -1;
    return selectAvailableCourseLine(race, LINE_ATTACK);
}

/* Chooses the pit-entry line when it is available and not already selected. */
int selectPitLaneLine(RaceSimulation *race, int line)
{
    if (!race->enemyLines->lines[LINE_PIT_IN])
        return -1;
    return line != LINE_PIT_IN ? LINE_PIT_IN : -1;
}

/* Chooses the pit-service line when it is available and not already selected. */
int selectPitServiceLine(RaceSimulation *race, int line)
{
    if (!race->enemyLines->lines[LINE_PIT_STOP])
        return -1;
    return line != LINE_PIT_STOP ? LINE_PIT_STOP : -1;
}

/* Changes AI driving mode and performs the required course-line transition. */
extern "C" int setCarDrivingMode(RaceSimulation *race, CarState *car, int mode)
{
    int line;
    switch (mode) {
    case AI_MODE_PIT_ENTRY:
        car->lapFlags |= LAP_PIT_REQUESTED;
        /* fall through */
    case AI_MODE_PIT_EXIT:
        if (car->line == LINE_PIT_IN)
            break;
        line = selectPitLaneLine(race, car->line);
        if (line == -1)
            return 0;
        setCarCourseLine(race, car, line);
        break;
    case AI_MODE_PIT_SERVICE:
        line = selectPitServiceLine(race, car->line);
        if (line == -1)
            return 0;
        setCarCourseLine(race, car, line);
        invalidateCarCorners(race, car->carIndex);
        break;
    case AI_MODE_NORMAL:
        car->recoveryState = RECOVERY_NONE;
        /* fall through */
    case AI_MODE_CRUISE:
    default:
        if (car->drivingMode == AI_MODE_PIT_ENTRY || car->drivingMode == AI_MODE_PIT_EXIT ||
            car->drivingMode == AI_MODE_PIT_SERVICE) {
        case AI_MODE_GUIDED_STOP: /* Force the same line change regardless of the previous mode. */
            line = selectAvailableCourseLine(race, LINE_ATTACK);
            setCarCourseLine(race, car, line);
        } else if (!car->controlMode && !car->drivingMode) {
            syncCarCourseLine(race, car);
        }
        break;
    case AI_MODE_STRAIGHT_STOP:
    case AI_MODE_STOPPED:
        break;
    }
    car->drivingMode = mode;
    return 1;
}

/* Marks a vehicle finished and returns it to cruise mode when appropriate. */
void applyPostFinishDrivingMode(RaceVehicle *vehicle)
{
    CarState *car = &vehicle->getState();
    RaceSimulation *race = vehicle->race;
    if (!car->finished) {
        car->finished = 1;
        if (car->drivingMode >= AI_MODE_PIT_ENTRY && car->drivingMode <= AI_MODE_PIT_EXIT)
            return;
    }
    setCarDrivingMode(race, car, AI_MODE_CRUISE);
}

/* Reports that the car is not in the pit lane. */
int isDistanceInPitLane()
{
    return 0;
}

/* Controls launch throttle and brake inputs while holding the requested launch state. */
void holdLaunchRpm(CarState *car, int, int ticks)
{
    CarPhysics *physics = &car->physics;
    car->clutchEngagement = 0;
    if (ticks > FRAME_RATE * 2 / 5) {
        if (!car->launchThrottleActive) {
            if (car->rpm < 2 * physics->transmission.redlineRpm - physics->engine.maximumRpm)
                car->launchThrottleActive = 1;
        } else {
            if (car->rpm >= (physics->engine.maximumRpm + physics->transmission.redlineRpm) / 2)
                car->launchThrottleActive = 0;
        }
        if (car->launchThrottleActive)
            car->throttleInput = 4096;
        else
            car->throttleInput = 0;
    } else {
        car->throttleInput = 2560 - ((car->rpm - physics->transmission.redlineRpm) << 13) /
                                        physics->engine.maximumRpm;
        if (car->throttleInput > 4096)
            car->throttleInput = 4096;
        else if (car->throttleInput < 0)
            car->throttleInput = 0;
    }
    car->brakeInput = 0;
    car->throttleDemand = car->throttleInput;
    for (int i = 3; i >= 0; --i)
        car->wheels[i].brakeInput = 0;
    car->steeringAngle = 0;
}

/* Converts bounded speed error into a clamped throttle demand. */
int computeSpeedErrorThrottle(int speed, int target, int base, int gain)
{
    int delta = speed - target;
    if (delta < -10 * KMH)
        delta = -10 * KMH;
    else if (delta > 10 * KMH)
        delta = 10 * KMH;
    delta = base + mulShift<12>(gain, delta);
    if (delta > 4096)
        delta = 4096;
    else if (delta < 0)
        delta = 0;
    return delta;
}

/* Applies target-speed throttle and braking demand to the car. */
void applyTargetSpeed(CarState *car, int target, int gain)
{
    int amount = computeSpeedErrorThrottle(car->speed, target - 2 * KMH, 3072, gain);
    car->throttleDemand = amount;
    if (amount == 0 && target < car->speed) {
        for (unsigned int i = 0; i < 4; ++i)
            car->wheels[i].brakeInput = 4096;
    }
    if (amount != 4096 && amount != 0)
        ++car->shiftTimer;
}

/* Finds a sufficiently separated lookahead vector on the car's active line. */
int computeLookaheadVector(RaceSimulation *race, CarState *car, int offset, int *outX, int *outY)
{
    int x, y, dx, dy;
    int line = car->line;
    int index = car->lineIndex;
    for (int i = 0; i < 10; ++i) {
        int position = car->linePosition + offset;
        if (line != LINE_PIT_STOP)
            interpolateCourseLinePosition(race, line, index, position, &x, &y);
        else
            interpolatePitLinePosition(race, line, index, position, &x, &y);
        dx = x - car->position[0];
        dy = y - car->position[1];
        if (approximateDistance2D(dx, dy) >= 5 << 12)
            break;
        if (i < 9)
            offset += 0x10000;
    }
    *outX = dx;
    *outY = dy;
    return offset;
}

/* Moves steering toward a target at the vehicle's steering rate. */
void stepSteeringToward(RaceVehicle *vehicle, CarState *car, int target)
{
    int step = (car->physics.steeringRate * vehicle->timeStep) >> 16;
    short &value = car->steeringAngle;
    if (value < target) {
        value += step;
        if (value > target)
            value = target;
    } else if (value > target) {
        value -= step;
        if (value < target)
            value = target;
    }
}

/* Steers and brakes until the vehicle is stopped, then enters stopped mode. */
void brakeToStop(RaceVehicle *vehicle, RaceSimulation *race, CarState *car, int target)
{
    stepSteeringToward(vehicle, car, target);
    int x = car->yawVelocity / 128;
    int z = car->rollVelocity / 16;
    int y = car->pitchVelocity / 16;
    car->throttleInput = 0;
    car->throttleDemand = 0;
    int speed = approximateDistance3D(car->velocity[0], car->velocity[1], car->velocity[2]);
    int rotation = approximateDistance3D(x, z, y);
    bool stopped = speed < KMH / 4 && rotation < DEGREES(3);
    if (stopped) {
        car->brakeInput = 0;
        for (unsigned int i = 0; i < 4; ++i)
            car->wheels[i].brakeInput = 0;
        setCarDrivingMode(race, car, AI_MODE_STOPPED);
    } else {
        car->brakeInput = 4096;
        for (unsigned int i = 0; i < 4; ++i)
            car->wheels[i].brakeInput = 4096;
    }
}

/* Centers steering and releases throttle and brake controls at rest. */
void releaseControlsAtRest(RaceVehicle *vehicle, CarState *car)
{
    stepSteeringToward(vehicle, car, 0);
    car->throttleInput = 0;
    car->brakeInput = 0;
    car->throttleDemand = 0;
    for (unsigned int i = 0; i < 4; ++i)
        car->wheels[i].brakeInput = 0;
}

/* Computes AI recovery, steering, throttle, braking, and passing controls for one step. */
extern "C" void updateAiDrivingControls(RaceVehicle *vehicle, RaceSimulation *race, CarState *car,
                                        int index)
{
    CarPhysics *physics = &car->physics;
    if (car->drivingMode == AI_MODE_STRAIGHT_STOP) {
        brakeToStop(vehicle, race, car, 0);
        return;
    }

    int rule;
    AiDriverSettings *params = &car->aiSettings;
    int direction = 0;
    int drive = 0;
    int brake = 0;
    int scale = updateAiBrakingAndThrottleScale(race, car, index, &rule);
    int oversteer = 0;
    int steer;
    /* In the first three seconds of the race it goes straight ahead. */
    if (car->segment == SEGMENT_STRAIGHT && race->clock / 3 < 3 * 1000) {
        drive = 1;
        steer = 0;
    } else {
        int dx, dy;
        int forwardX = -g_sineTable[car->yaw & 4095];
        int forwardY = g_cosineTable[car->yaw & 4095];
        int lookahead;                  /* 16 fraction bits */
        if (car->drivingMode == AI_MODE_PIT_SERVICE)
            lookahead = 5 << 16;
        else if (car->drivingMode == AI_MODE_PIT_EXIT && car->shortLookahead)
            lookahead = 20 << 16;
        else if (car->recoveryState >= RECOVERY_BACKWARDS)
            lookahead = car->recoveryState == RECOVERY_BACKWARDS ? 10 << 16 : 40 << 16;
        else
            lookahead = interpolateLookahead(params, car->speed);

        computeLookaheadVector(race, car, lookahead, &dx, &dy);
        int target = ATAN2_Q12_BY_PI(-dx, dy, 3.1415927f);
        int angle = getAngleDifference(target, car->yaw);
        int error = angle;
        if (angle < 0)
            error = -angle;
        switch (car->recoveryState) {
        case RECOVERY_BACKWARDS:
            if (error < DEGREES(10)) {
                if (car->speed > 30 * KMH)
                    car->recoveryState = RECOVERY_NONE;
                else
                    car->recoveryState = RECOVERY_FORWARDS;
            } else if (car->wallContactMask & CONTACT_REAR_CORNERS) {
                car->recoveryState = RECOVERY_FORWARDS;
            }
            break;
        case RECOVERY_FORWARDS:
            if (error < DEGREES(40) && car->speed > 30 * KMH)
                car->recoveryState = RECOVERY_NONE;
            else if ((car->wallContactMask & CONTACT_FRONT_CORNERS) &&
                     (car->wallContactMask == CONTACT_FRONT_CORNERS || error > DEGREES(60)))
                car->recoveryState = RECOVERY_BACKWARDS;
            break;
        default:
            if (error > DEGREES(80))
                car->recoveryState = RECOVERY_FORWARDS;
            else if (car->wallContactMask == CONTACT_FRONT_CORNERS)
                car->recoveryState = RECOVERY_BACKWARDS;
            break;
        }

        if (car->speed > 2 * KMH)
            direction = 1;
        else if (car->speed < -2 * KMH)
            direction = -1;
        int threshold = DEGREES(60);
        if (car->recoveryState == RECOVERY_BACKWARDS) {
            if (car->speed >= 0)
                threshold = DEGREES(10);
            else if (car->speed > -30 * KMH)
                threshold = DEGREES(10) - car->speed * DEGREES(50) / (30 * KMH);
        }
        if (error < threshold || car->recoveryState == RECOVERY_FORWARDS) {
            if (car->speed > -2 * KMH)
                drive = 1;
            else
                brake = 1;
        } else {
            if (car->speed > 2 * KMH)
                brake = 1;
            else
                drive = -1;
        }

        if (!direction) {
            steer = 0;
        } else {
            if (drive == 1) {
                int distanceSq = ((long)dx * dx + (long)dy * dy) >> 12;
                int speedSq = ((long)car->velocity[0] * car->velocity[0] +
                               (long)car->velocity[1] * car->velocity[1]) >> 12;
                int speed = (int)(sqrtf(speedSq / 4096.0f) * 4096.0f);
                int vx, vy;
                if (speed < 5 * KMH) {
                    vx = forwardX;
                    vy = forwardY;
                } else {
                    int heading =
                        ATAN2_Q12_BY_PI(-car->velocity[0], car->velocity[1], 3.1415927f);
                    vx = -g_sineTable[heading & 4095];
                    vy = g_cosineTable[heading & 4095];
                }
                int cross = dotQ12(vy, dx, -vx, dy);
                int turn = mulShiftWide<12>((long)speed * cross / distanceSq, 2 * INVERSE_TWO_PI);
                int desired = -turn;
                if (car->speed < 0)
                    desired = turn;
                int yaw = car->yawVelocity;
                if (yaw < 0)
                    yaw = -(-yaw >> 7);
                else
                    yaw >>= 7;
                steer = 0;
                if (desired > 0) {
                    if (yaw < desired) {
                        steer = mulShift<12>(desired - yaw, params->steeringGain);
                        if (steer > physics->peakSlipAngle) {
                            oversteer = (steer << 12) / physics->peakSlipAngle;
                            steer = physics->peakSlipAngle;
                        }
                    }
                } else if (desired < 0) {
                    if (desired < yaw) {
                        steer = -(((yaw - desired) * params->steeringGain) >> 12);
                        if (steer < -physics->peakSlipAngle) {
                            oversteer = (-steer << 12) / physics->peakSlipAngle;
                            steer = -physics->peakSlipAngle;
                        }
                    }
                }
                steer += (car->wheels[0].slipAngle + car->wheels[1].slipAngle) / 2;
                if (steer > DEGREES(45))
                    steer = DEGREES(45);
                else if (steer < -DEGREES(45))
                    steer = -DEGREES(45);
                if (direction == -1)
                    steer = -steer;
            } else {
                if (angle < -DEGREES(20))
                    steer = -DEGREES(30);
                else if (angle > DEGREES(20))
                    steer = DEGREES(30);
                else
                    steer = mulShift<12>(angle, DEGREES(30) * 4096 / DEGREES(20));
                if (direction == -1)
                    steer = -steer;
            }
        }
    }

    if (car->drivingMode == AI_MODE_GUIDED_STOP) {
        brakeToStop(vehicle, race, car, steer);
        return;
    }
    if (car->controlMode == CONTROL_AI || car->drivingMode)
        stepSteeringToward(vehicle, car, steer);
    car->throttleDemand = 0;
    for (unsigned int i = 0; i < 4; ++i)
        car->wheels[i].brakeInput = 0;
    car->throttleInput = 0;
    car->brakeInput = 0;

    if (drive == 1) {
        int previousSpeed, targetSpeed, type;
        int allowChange = 0;
        car->shortLookahead = 0;
        if (car->line == LINE_PIT_STOP) {
            car->shortLookahead = 1;
            targetSpeed = previousSpeed = 20 * KMH;
            type = SEGMENT_BRAKING;
        } else if (car->line != LINE_PIT_IN) {
            previousSpeed = car->segmentSpeed;
            allowChange = 1;
            targetSpeed = car->nextSegmentSpeed;
            type = car->segment;
        } else {
            int length = getCourseLengthFixed(race);
            EnemyLine *line = race->enemyLines->lines[LINE_PIT_STOP];
            int count = line->pointCount;
            EnemyLinePoint *points = line->points;
            int distance = car->linePosition;
            if (distance < length / 2)
                distance += length;
            if (distance < points[1].distance) {
                previousSpeed = 102 * KMH;
                if (car->segmentSpeed < previousSpeed)
                    previousSpeed = car->segmentSpeed;
                targetSpeed = 102 * KMH;
                if (car->nextSegmentSpeed < targetSpeed)
                    targetSpeed = car->nextSegmentSpeed;
                type = car->segment;
            } else if (distance < points[2].distance) {
                targetSpeed = previousSpeed = 79 * KMH;
                type = SEGMENT_BRAKING;
            } else if (distance < points[count - 3].distance) {
                car->shortLookahead = 1;
                targetSpeed = previousSpeed = 79 * KMH;
                type = SEGMENT_LEFT_CURVE;
            } else {
                previousSpeed = car->segmentSpeed;
                targetSpeed = car->nextSegmentSpeed;
                type = car->segment;
            }
        }
        switch (type) {
        case SEGMENT_BRAKING:
            applyTargetSpeed(car, targetSpeed, -8192);
            break;
        case SEGMENT_BRAKING_IN_CURVE:
            applyTargetSpeed(car, targetSpeed, -4096);
            break;
        case SEGMENT_LEFT_CURVE:
        case SEGMENT_RIGHT_CURVE:
            applyTargetSpeed(car, previousSpeed, -2048);
            if (rule == RULE_FREE) {
                if (car->throttleDemand == 4096) {
                    if (type == SEGMENT_LEFT_CURVE)
                        rule = RULE_NOT_TO_RIGHT;
                    else
                        rule = RULE_NOT_TO_LEFT;
                } else {
                    rule = RULE_KEEP_IN_CURVE;
                }
            }
            break;
        case SEGMENT_STRAIGHT:
            car->throttleDemand = 4096;
            break;
        }
        car->throttleDemand = (scale * car->throttleDemand) >> 12;
        if (car->line != LINE_PIT_IN) {
            if (rule > RULE_FREE && (rule < RULE_NOT_TO_LEFT || rule == RULE_KEEP_IN_CURVE))
                allowChange = 0;
            if (allowChange) {
                if (car->throttleCut) {
                    int line = car->line;
                    int right = -1, left = -1;
                    if (!car->proximity[PROXIMITY_FRONT_LEFT])
                        left = selectLeftPassingLine(race, line, car->lineIndex,
                                                     car->linePosition);
                    if (!car->proximity[PROXIMITY_FRONT_RIGHT])
                        right = selectRightPassingLine(race, line, car->lineIndex,
                                                       car->linePosition);
                    if (car->nextSegment == SEGMENT_LEFT_CURVE) {
                        if (left >= 0)
                            setCarCourseLine(race, car, left);
                        else
                            goto tryRight;
                    } else if (car->nextSegment == SEGMENT_RIGHT_CURVE && right >= 0) {
                        setCarCourseLine(race, car, right);
                    } else if (left >= 0 && rule != RULE_NOT_TO_LEFT) {
                        setCarCourseLine(race, car, left);
                    } else {
                    tryRight:
                        if (right >= 0 && rule != RULE_NOT_TO_RIGHT)
                            setCarCourseLine(race, car, right);
                        else
                            goto stay;
                    }
                } else {
                    int line;
                stay:
                    car->throttleDemand =
                        ((4096 - car->throttleCut) * car->throttleDemand) >> 12;
                    if (!(car->proximity[PROXIMITY_FRONT] + car->proximity[PROXIMITY_FRONT_LEFT] +
                          car->proximity[PROXIMITY_FRONT_RIGHT] + car->proximity[PROXIMITY_LEFT] +
                          car->proximity[PROXIMITY_RIGHT])) {
                        line = selectReturnLine(race, car->line);
                        if (line != -1)
                            setCarCourseLine(race, car, line);
                    } else {
                        int atLeft = car->proximity[PROXIMITY_LEFT];
                        int atRight = car->proximity[PROXIMITY_RIGHT];
                        int both = atLeft && atRight;
                        int either = atLeft || atRight;
                        if (either && !both) {
                            int current = car->line;
                            if (atLeft && rule != RULE_NOT_TO_RIGHT &&
                                (line = selectRightPassingLine(race, current, car->lineIndex,
                                                               car->linePosition)) != -1)
                                setCarCourseLine(race, car, line);
                            else if (atRight && rule != RULE_NOT_TO_LEFT &&
                                     (line = selectLeftPassingLine(race, current, car->lineIndex,
                                                                   car->linePosition)) != -1)
                                setCarCourseLine(race, car, line);
                        }
                    }
                }
            }
        } else if ((car->proximity[PROXIMITY_LEFT] && car->proximity[PROXIMITY_FRONT_LEFT]) ||
                   (car->proximity[PROXIMITY_RIGHT] && car->proximity[PROXIMITY_FRONT_RIGHT])) {
            car->throttleDemand /= 2;
        }
        car->throttleInput = car->throttleDemand;
        car->brakeInput = car->wheels[0].brakeInput;
        if (car->controlMode == CONTROL_AI || car->drivingMode)
            car->gearRequest.reverse = 0;
    } else {
        if (drive == -1) {
            car->gearRequest.reverse = 1;
            car->throttleDemand = 4096;
        } else {
            car->gearRequest.reverse = 0;
            car->throttleDemand = 0;
        }
        for (unsigned int i = 0; i < 4; ++i)
            car->wheels[i].brakeInput = brake * 4096;
        car->throttleInput = car->throttleDemand;
        car->brakeInput = car->wheels[0].brakeInput;
    }
    if (oversteer && car->gear >= 2) {
        int excess = oversteer - 4096;
        int factor = 4096 - ((params->throttleGain * excess) >> 12);
        if (factor < 0)
            factor = 0;
        car->throttleInput = car->throttleDemand = (factor * car->throttleDemand) >> 12;
        excess = (params->brakeGain * excess) >> 12;
        short amount = car->wheels[0].brakeInput + excess;
        if (amount > 4096)
            amount = 4096;
        for (unsigned int i = 0; i < 4; ++i)
            car->wheels[i].brakeInput = amount;
        car->brakeInput = amount;
    }
}

/* Runs the AI clutch, launch, stopped, and driving-control state machine. */
extern "C" void updateAiDriver(RaceVehicle *vehicle, DriverInput *)
{
    CarState *car = &vehicle->state;
    int index = car->carIndex;
    RaceSimulation *race = vehicle->race;
    car->handbrakeInput = 0;
    vehicle->state.gearRequest.reverse = 0;
    vehicle->state.gearRequest.shift = 0;
    if (car->physics.transmission.gearCount == GEARS_REGULATED) {
        updateSpeedBasedClutch(car);
        if (!car->clutchEngagement) {
            if (car->drivingMode == AI_MODE_STOPPED)
                releaseControlsAtRest(vehicle, car);
        } else {
            updateAiDrivingControls(vehicle, race, car, index);
        }
    } else if (car->countdownActive) {
        holdLaunchRpm(car, index, -FRAME_RATE);
    } else if (car->startDelay) {
        holdLaunchRpm(car, index, car->startDelay);
    } else if (car->drivingMode == AI_MODE_STOPPED) {
        car->clutchEngagement = 0;
        releaseControlsAtRest(vehicle, car);
    } else {
        CarPhysics *physics = &vehicle->state.physics;
        if (!car->driveState) {
            car->clutchEngagement = 0;
            if (car->rpm > physics->transmission.redlineRpm * 3 / 4)
                car->clutchEngagement = 4096;
        } else {
            car->clutchEngagement = 4096;
            if (car->rpm < physics->engine.minimumRpm)
                car->clutchEngagement = 0;
        }
        updateAiDrivingControls(vehicle, race, car, index);
    }
}
