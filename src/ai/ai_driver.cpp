/* Driver input shaping, clutch engagement, and steering/pedal control updates. */
#include "car_simulation.h"
#include "fixed_point.h"

/* Set clutch engagement for the simulated transmission and start-state rules. */
void updateClutchEngagement(CarState *car, DriverInput *, GearRequest *, int)
{
    CarPhysics *physics = &car->physics;
    if (car->countdownActive || car->startDelay || car->drivingMode == AI_MODE_STOPPED ||
        (physics->transmission.drivenAxle == 1 && car->handbrakeInput == 4096)) {
        car->clutchEngagement = 0;
    } else if (!car->driveState) {
        car->clutchEngagement = 0;
        if (car->brakeInput != 4096)
            car->clutchEngagement = 4096;
    } else {
        car->clutchEngagement = 4096;
        if (car->rpm < physics->engine.minimumRpm)
            car->clutchEngagement = 0;
    }
}

/* Set regulated-transmission clutch engagement from brake, speed, and race state. */
extern "C" void updateSpeedBasedClutch(CarState *car)
{
    if (car->countdownActive || car->startDelay || car->drivingMode == AI_MODE_STOPPED) {
        car->clutchEngagement = 0;
    } else if (!car->driveState) {
        car->clutchEngagement = 0;
        if (!car->brakeInput)
            car->clutchEngagement = 4096;
    } else {
        car->clutchEngagement = 4096;
        if (car->brakeInput && car->speed < KMH && car->speed > -KMH)
            car->clutchEngagement = 0;
    }
}

/* Lets the car creep, and changes to forwards when it still rolls back. */
void applyLowSpeedThrottleAssist(CarState *car, DriverInput *input, GearRequest *request)
{
    if (!car->clutchEngagement)
        return;
    int value = car->speed;
    if (!car->gear)
        value = -value;
    if (value >= -KMH) {
        value = 12 * KMH - value;
        if (value > 0) {
            value = car->throttleInput + (value << 12) / (96 * KMH);
            if (value > 4096)
                value = 4096;
            car->throttleInput = value;
        }
    }
    if (!input->throttle && !input->reverse && car->speed < -KMH)
        request->reverse = 1;
}

/* What the display shows, and whether the full throttle is still held. */
void updateDriverInputIndicators(CarState *car, DriverInput *input)
{
    if ((input->flags & DriverInput::ANALOG_STEERING) == 0) {
        if (!input->steering)
            car->steeringPercent = 0;
        else if (input->steering > 0)
            car->steeringPercent = 100;
        else
            car->steeringPercent = -100;
    } else {
        car->steeringPercent = input->steering * 100 >> 12;
    }
    if (!(input->flags & DriverInput::ANALOG_THROTTLE)) {
        if (!input->throttle)
            car->fullThrottleLatch = 0;
    } else if (input->throttle != 4096) {
        car->fullThrottleLatch = 0;
    }
}

/* Convert driver input into bounded steering, pedal, clutch, and gear requests. */
void processDriverInput(RaceVehicle *vehicle, CarState *car, DriverInput *input,
                        GearRequest *request)
{
    CarPhysics *physics = &car->physics;
    /* When the front wheels slide, the wheel may turn up to their slip angle. */
    short angle = (car->wheels[0].slipAngle + car->wheels[1].slipAngle) / 2;
    int speed = car->speed;
    if (speed < 0)
        speed = -speed;
    int scaled = speed * 461 >> 12;     /* km/h with 7 fraction bits */
    if (scaled > 32767)
        scaled = 32767;
    short limit = interpolateCurve(&physics->steeringCurve, scaled);
    short threshold = physics->peakSlipAngle;
    if (limit < threshold)
        threshold = limit;
    if (car->speed < 30 * KMH || (angle >= -threshold && angle <= threshold)) {
        car->steeringLimitRight = limit;
        car->steeringLimitLeft = -limit;
        car->countersteer = 0;
    } else if (angle > 0) {
        car->steeringLimitRight = angle;
        if (angle > physics->countersteeringAngle)
            car->steeringLimitRight = physics->countersteeringAngle;
        car->steeringLimitLeft = -limit;
        car->countersteer = car->steeringLimitRight;
    } else if (angle < 0) {
        car->steeringLimitRight = limit;
        car->steeringLimitLeft = angle;
        if (angle < -physics->countersteeringAngle)
            car->steeringLimitLeft = -physics->countersteeringAngle;
        car->countersteer = car->steeringLimitLeft;
    }
    if ((input->flags & DriverInput::ANALOG_STEERING) == 0) {
        short target;
        if (input->steering > 0)
            target = car->steeringLimitRight;
        else if (input->steering < 0)
            target = car->steeringLimitLeft;
        else
            target = 0;
        int acceleration = mulShift<12>(target - car->steeringAngle, g_steerErrorGain) -
                           mulShift<12>(car->steeringVelocity, g_steerVelocityDamping);
        if (!target)
            acceleration -= mulShift<12>(car->steeringAngle, g_steerCenteringGain);
        car->steeringVelocity += mulShift<16>(acceleration, vehicle->timeStep);
        int rate = car->steeringVelocity;
        int maximumRate = physics->steeringRate;
        if (rate > maximumRate)
            rate = maximumRate;
        else if (rate < -maximumRate)
            rate = -maximumRate;
        int next = car->steeringAngle + mulShift<16>(rate, vehicle->timeStep);
        if (target > 0 && next > target) {
            car->steeringAngle = target;
            car->steeringVelocity = 0;
        } else if (target < 0 && next < target) {
            car->steeringAngle = target;
            car->steeringVelocity = 0;
        } else if (car->steeringAngle < target && next >= target) {
            car->steeringAngle = target;
            car->steeringVelocity = 0;
        } else if (car->steeringAngle > target && next <= target) {
            car->steeringAngle = target;
            car->steeringVelocity = 0;
        } else
            car->steeringAngle = next;
    } else {
        int value;
        if (input->flags & DriverInput::CURVED_STEERING) {
            value = input->steering;
            if (value < 0)
                value = -value;
            value = interpolateCurve(&g_steeringCurve, value);
            if (input->steering < 0)
                value = -value;
        } else {
            value = input->steering * input->steering >> 12;
            if (input->steering < 0)
                value = -value;
        }
        short target = value >= 0 ? (car->steeringLimitRight * value >> 12)
                                  : -(car->steeringLimitLeft * value >> 12);
        int step = vehicle->timeStep * DEGREES(130) >> 16;
        int next = car->steeringAngle;
        if (next < target) {
            next += step;
            if (next > target)
                next = target;
        } else if (next > target) {
            next -= step;
            if (next < target)
                next = target;
        }
        car->steeringAngle = next;
    }
    if (car->countersteer) {
        car->countersteer = (car->steeringAngle << 12) / car->countersteer;
        if (car->countersteer < 0)
            car->countersteer = 0;
        else if (car->countersteer > 4096)
            car->countersteer = 4096;
    }
    int shiftMode = car->drivingMode ? SHIFT_AUTOMATIC : car->shiftMode;
    if (!(input->flags & DriverInput::ANALOG_THROTTLE)) {
        short rise = g_pedalRates[0];
        short change = -g_pedalRates[1];
        if (input->reverse && !car->startDelay) {
            request->reverse = 1;
            change = rise;
        } else {
            request->reverse = 0;
            if (input->throttle)
                change = rise;
        }
        short throttle = change + car->throttleInput;
        if (throttle > 4096)
            throttle = 4096;
        else if (throttle < 0)
            throttle = 0;
        car->throttleInput = throttle;
    } else {
        if (input->reverse) {
            request->reverse = 1;
            if (!(input->flags & DriverInput::ANALOG_REVERSE))
                car->throttleInput = 4096;
            else
                car->throttleInput = input->reverse;
        } else {
            request->reverse = 0;
            car->throttleInput = input->throttle;
        }
        /* An analog pedal works from an eighth on. */
        if (car->throttleInput)
            car->throttleInput = (car->throttleInput * (4096 - 512) >> 12) + 512;
    }
    if (!(input->flags & DriverInput::ANALOG_BRAKE)) {
        if (input->brake) {
            car->brakeInput += g_pedalRates[2];
            if (car->brakeInput > 4096)
                car->brakeInput = 4096;
        } else {
            car->brakeInput -= g_pedalRates[3];
            if (car->brakeInput < 0)
                car->brakeInput = 0;
        }
    } else {
        car->brakeInput = input->brake;
        if (car->brakeInput)
            car->brakeInput = (car->brakeInput * (4096 - 512) >> 12) + 512;
    }
    if (!car->startDelay)
        request->shift = input->shift;
    else
        request->shift = 0;
    if (!(input->flags & DriverInput::ANALOG_HANDBRAKE)) {
        if (input->handbrake) {
            car->handbrakeInput += g_pedalRates[4];
            if (car->handbrakeInput > 4096)
                car->handbrakeInput = 4096;
        } else {
            car->handbrakeInput -= g_pedalRates[5];
            if (car->handbrakeInput < 0)
                car->handbrakeInput = 0;
        }
    } else {
        car->handbrakeInput = input->handbrake;
        if (car->handbrakeInput)
            car->handbrakeInput = (car->handbrakeInput * (4096 - 512) >> 12) + 512;
    }
    if (car->physics.transmission.gearCount == GEARS_REGULATED) {
        updateSpeedBasedClutch(car);
        applyLowSpeedThrottleAssist(car, input, request);
    } else {
        updateClutchEngagement(car, input, request, shiftMode);
        if (car->physics.transmission.gearCount == GEARS_VARIABLE) {
            int value = car->speed;
            if (!car->gear)
                value = -value;
            if (value >= -KMH) {
                value = 10 * KMH - value;
                if (value > 0) {
                    value = car->throttleInput + (value << 12) / (20 * KMH);
                    if (value > 4096)
                        value = 4096;
                    car->throttleInput = value;
                }
                if (!input->throttle && !input->reverse && !car->gear)
                    request->reverse = 1;
            }
        }
    }
}

/* Apply processed driver requests and copy braking to all wheels. */
void applyDriverInput(RaceVehicle *vehicle, CarState *car, DriverInput *input)
{
    processDriverInput(vehicle, car, input, &car->gearRequest);
    car->throttleDemand = car->throttleInput;
    for (unsigned int i = 0; i < 4; i++)
        car->wheels[i].brakeInput = car->brakeInput;
}

/* Read the active controller and dispatch player or AI control for the vehicle. */
void updateVehicleControls(RaceVehicle *vehicle)
{
    CarState *car = &vehicle->state;
    DriverInput input;
    vehicle->input->read(&input);
    car->fullThrottleLatch = 1;
    switch (car->controlMode) {
    case CONTROL_PLAYER:
        updateDriverInputIndicators(car, &input);
        if (!car->drivingMode || car->startDelay)
            applyDriverInput(vehicle, car, &input);
        else
            updateAiDriver(vehicle, &input);
        break;
    case CONTROL_AI:
        updateAiDriver(vehicle, &input);
        break;
    }
}

short g_steeringCurveInput[12] = { 0, 512, 1024, 1536, 2048, 2560, 3072, 3584, 4096, 0, 0, 0 };
short g_steeringCurveOutput[12] = { 0, 1720, 2600, 3160, 3510, 3730, 3880, 3980, 4096, 0, 0, 0 };
struct CurveShort g_steeringCurve = { 9, g_steeringCurveInput, g_steeringCurveOutput };

/* Rise and fall of the throttle, of the brake and of the handbrake. A pedal needs a tenth of a
   second for its whole way; the handbrake is there at once. */
short g_pedalRates[6] __attribute__((aligned(8))) = { 682, 682, 682, 682, 4096, 4096 };

int g_steerErrorGain = 100 << 12;
int g_steerVelocityDamping = 5 << 12;
int g_steerCenteringGain = 50 << 12;
