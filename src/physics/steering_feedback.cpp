/* Wheel skid, dust, engine, and controller feedback for one vehicle step. */
#include "car_simulation.h"
#include "fixed_point.h"
#include "race_course.h"
#include "tire_feedback.h"

/* The sound, smoke and vibration that the car makes in this step. */
/* Update wheel sound and dust levels plus the car's engine and vibration outputs. */
extern "C" void updateVehicleFeedback(RaceVehicle *vehicle)
{
    CarState *car = &vehicle->state;
    unsigned int dust = 0;
    int baseLevel, damperLevel = 0, kerbLevel = 0, impactLevel = 0;
    int braking, drive, level;

    drive = ((car->wheels[0].slip * car->wheels[0].slip >> 12) +
             (car->wheels[1].slip * car->wheels[1].slip >> 12)) / 2 + 409;
    drive = (long)(car->wheels[0].drivingForce + car->wheels[1].drivingForce) * drive >> 12;
    if (drive < 0)
        drive = -drive;
    drive = drive * 2 / 3;
    if (drive > 1365)
        drive = 1365;
    braking = car->wheels[0].brakingForce + car->wheels[1].brakingForce;
    braking /= 12;
    braking = (long)braking * braking >> 12;
    if (braking > 1365)
        braking = 1365;
    baseLevel = drive + braking;

    if (car->impactTimer == FRAME_RATE || car->heldImpact < car->impactStrength)
        car->heldImpact = car->impactStrength;
    else if (car->impactTimer < FRAME_RATE * 3 / 5)
        car->heldImpact = 0;
    if (car->heldImpact)
        impactLevel = (car->heldImpact << 3) + 1024;

    for (int i = 0; i < 4; ++i) {
        CarWheelState *wheel = &car->wheels[i];
        if (!car->countdownActive) {
            if (wheel->damperForce > 0) {
                int v = wheel->damperForce / 12;
                if (v > 4096)
                    v = 4096;
                damperLevel += v;
            }
            if (i < 2 && wheel->surface == SURFACE_KERB) {
                int v = mulShiftWide<12>(wheel->load / 8, car->speed / 64);
                if (v < 0)
                    v = -v;
                if (v > 1024)
                    v = 1024;
                kerbLevel += v;
            }
        }
        if (!wheel->load) {
            wheel->soundLevel = 0;
            wheel->dust = 0;
            wheel->soundPitch = 0;
            wheel->cloudDistance = 255;
            continue;
        }
        int surface = wheel->surface;
        CarWheelState *sample = &car->wheels[i];
        int offRoad = 0;
        if (surface <= SURFACE_LAST_DUSTY) {
            if (surface >= SURFACE_FIRST_DUSTY)
                offRoad = 1;
        }
        short slip = wheel->slip;
        if (slip >= 0) {
            slip >>= 5;
            if (slip > 127)
                slip = 127;
        } else {
            slip = -slip >> 5;
            if (slip < -128)
                slip = -128;
        }
        int velocity =
            mulShiftWide<12>(g_cosineTable[sample->steeringAngle & 4095], sample->velocityY) +
            mulShiftWide<12>(g_sineTable[sample->steeringAngle & 4095], sample->velocityX);
        int add, level;
        if (wheel->surface != SURFACE_KERB) {
            level = g_tireFeedbackTable.skidScale * velocity >> 12;
            level = level * level >> 12;
            if (level > g_tireFeedbackTable.skidCap)
                level = g_tireFeedbackTable.skidCap;
            add = 0;
            if (slip > 0) {
                if (sample->velocityX < -2 * KMH || sample->velocityX > 2 * KMH) {
                    if (slip == 127) {
                        add = g_tireFeedbackTable.skidSlipCap;
                    } else {
                        add = slip * g_tireFeedbackTable.skidBrake / 100 +
                              g_tireFeedbackTable.skidBias;
                        if (add > g_tireFeedbackTable.skidSlipCap)
                            add = g_tireFeedbackTable.skidSlipCap;
                    }
                }
            } else {
                add = -slip * g_tireFeedbackTable.skidDrive / 100 + g_tireFeedbackTable.skidBias;
                if (add > g_tireFeedbackTable.skidSlipCap)
                    add = g_tireFeedbackTable.skidSlipCap;
            }
            int skid = level + add;
            if (offRoad)
                skid += (wheel->groundSpeed >> 4) * g_tireFeedbackTable.skidSpeed / 100;
            if (skid > g_tireFeedbackTable.skidMax)
                skid = g_tireFeedbackTable.skidMax;
            else if (skid < g_tireFeedbackTable.skidMin)
                skid = 0;
            wheel->soundLevel = skid;
            wheel->soundPitch = 0;
            if (offRoad) {
                int v = (wheel->groundSpeed >> 5) + 64;
                if (v > 255)
                    v = 255;
                wheel->soundPitch = v;
            }
        } else {
            int v = (wheel->load >> 5) - 64;
            if (v < 0)
                v = 0;
            if (v > 255)
                v = 255;
            wheel->soundLevel = v;
            v = wheel->velocityX;
            if (v < 0)
                v = -v;
            v = (v >> 10) - 32;
            if (v < 0)
                v = 0;
            else if (v > 255)
                v = 255;
            wheel->soundPitch = v;
        }

        /* How far the tire slides to its side, whichever way it rolls: 60 degrees at most. */
        level = wheel->slipAngle;
        if (level < -DEGREES(90))
            level += DEGREES(180);
        else if (level < 0)
            level = -level;
        else if (level > DEGREES(90))
            level = DEGREES(180) - level;
        if (level > DEGREES(60))
            level = DEGREES(60);
        level = g_tireFeedbackTable.angleScale[offRoad] * level / 16;
        level = level * level >> 12;
        if (level > g_tireFeedbackTable.angleCap[offRoad])
            level = g_tireFeedbackTable.angleCap[offRoad];
        if (slip == 127) {
            add = g_tireFeedbackTable.dustSlipCap[offRoad];
        } else {
            if (slip > 0)
                add = slip * g_tireFeedbackTable.dustBrake[offRoad] / 100 +
                      g_tireFeedbackTable.dustBias[offRoad];
            else
                add = -slip * g_tireFeedbackTable.dustDrive[offRoad] / 100 +
                      g_tireFeedbackTable.dustBias[offRoad];
            if (add > g_tireFeedbackTable.dustSlipCap[offRoad])
                add = g_tireFeedbackTable.dustSlipCap[offRoad];
        }
        int strength = level + add;
        if (strength > g_tireFeedbackTable.dustMax[offRoad])
            strength = g_tireFeedbackTable.dustMax[offRoad];
        if (offRoad) {
            add = (wheel->groundSpeed >> 4) * g_tireFeedbackTable.dustSpeed / 100;
            if (add > g_tireFeedbackTable.dustSpeedCap)
                add = g_tireFeedbackTable.dustSpeedCap;
            strength += add;
            if (strength > 255)
                strength = 255;
            dust = strength;
        }
        if (strength < g_tireFeedbackTable.dustMin[offRoad])
            strength = 0;
        if (strength) {
            int way = wheel->cloudDistance + (vehicle->timeStep * wheel->groundSpeed >> 16);
            if (way >= g_tireFeedbackTable.interval[offRoad]) {
                wheel->cloudDistance = 0;
            } else {
                strength = 0;
                wheel->cloudDistance = way;
            }
        } else {
            wheel->cloudDistance = 255;
        }
        wheel->dust = strength;
    }

    car->dustTotal += (vehicle->timeStep * dust) >> 16;
    if (car->dustTotal > 480000)
        car->dustTotal = 480000;
    level = damperLevel + kerbLevel;
    if (level < baseLevel)
        level = baseLevel;
    if (level < impactLevel)
        level = impactLevel;
    level >>= 4;
    if (level > 255)
        level = 255;
    car->largeMotor = level;
    car->smallMotor = 0;
    if (car->impactTimer > FRAME_RATE * 4 / 5)
        car->smallMotor = 1;

    if (car->physics.transmission.gearCount != GEARS_REGULATED) {
        int boost = car->boostGain;
        if (boost > 4096)
            boost = 4096;
        int engine = boost - 1536;
        int exhaust = (boost * 3 + 4096) >> 7;
        if (engine < 0)
            engine = -engine;
        engine += 1536;
        int gain;
        if (car->driveState != DRIVE_ENGAGED) {
            gain = 2048;
        } else {
            int gear = car->gear;
            gain = ((long)car->physics.transmission.ratios[gear] << 12) /
                   car->physics.transmission.ratios[1];
            gain = gain * 7 / 8 + 512;
            if (gain > 4096)
                gain = 4096;
        }
        car->exhaustLevel = (car->exhaustLevel + exhaust) / 2;
        car->engineLevel = (car->engineLevel + (engine * gain >> 17)) / 2;
    }
}

/* Emit smoke sprites for wheels whose dust output exceeds the visibility threshold. */
void emitTireSmoke(RaceVehicle *vehicle)
{
    for (int i = 0; i < 4; ++i) {
        CarWheelState *wheel = &vehicle->state.wheels[i];
        float strength = wheel->dust / 255.0f;
        if (strength >= 0.2) {
            float x = (vehicle->state.position[0] + wheel->offset[0]) / 4096.0f;
            float y = wheel->groundHeight / 4096.0f;
            float z = (vehicle->state.position[1] + wheel->offset[1]) / 4096.0f;
            vehicle->course->texturePool.add(i & 1, x, y, -z, strength);
        }
    }
}

/* Send the car's two motor strengths to its input device. */
extern "C" void updateVehicleVibration(RaceVehicle *vehicle)
{
    unsigned char strengths[2];
    strengths[0] = vehicle->state.smallMotor;
    strengths[1] = vehicle->state.largeMotor;
    vehicle->input->setMotors(strengths);
}

struct TireFeedback g_tireFeedbackTable __attribute__((aligned(4))) = {
    50, 255,
    80, 255, 255, 55,
    255, 60,
    50,
    { 0, 0, 0 },
    { 20, 10 }, { 50, 255 },
    { 35, 80 }, { 100, 255 }, { 255, 140 }, { 120, 120 },
    { 130, 140 }, { 1, 0 },
    { 10, 1 },
    10, 255,
    { 0, 0, 0, 0, 0, 0, 0, 0 }
};
