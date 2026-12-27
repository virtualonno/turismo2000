/* Rev-limiter throttle torque scaling and twin-stage turbocharger boost simulation. */
#include "car_simulation.h"

/* Applies 500-RPM hysteresis rev limiting and scales net engine torque minus engine drag by throttle. */
extern "C" int computeThrottleOutput(CarState *car, int throttle)
{
    EngineCurve *engine = &car->physics.engine;
    int output = 0;

    if (!car->revLimiterActive) {
        if (car->rpm >= engine->maximumRpm)
            car->revLimiterActive = 1;
    } else if (car->rpm < engine->maximumRpm - 500) {
        car->revLimiterActive = 0;
    }
    if (!car->revLimiterActive)
        output = (long)throttle * (car->engineTorque + car->engineDrag) >> 12;
    return output - car->engineDrag;
}

/* Spools up to two turbo stages, updates blow-off release and boost gauge level, and returns net torque. */
extern "C" int computeEngineOutput(RaceVehicle *vehicle, CarState *car, int input)
{
    EngineCurve *engine = &car->physics.engine;
    int throttle = input;

    if (!engine->boostLimit) {
        car->boostGain = throttle;
        car->boostLevel = 0;
    } else {
        int limit = evaluateTurboBoostClamped(engine, car->rpm, car->rpm);
        int target = (((long)(car->boostGain * car->rpm) >> 12) << 12) / limit;
        for (int i = 0; i < 2; ++i) {
            if (engine->boostPeaks[i]) {
                int delta = (long)(target - car->turboRpms[i]) * engine->boostResponses[i] >> 12;
                int change = (long)delta * vehicle->timeStep >> 16;
                car->turboRpms[i] += change;
                if (car->turboRpms[i] < 0)
                    car->turboRpms[i] = 0;
            }
        }
        int pressure = evaluateTurboBoostClamped(engine, car->turboRpms[0], car->turboRpms[1]);
        int idle = 2048 - car->rpm / 4;
        if (idle < 256)
            idle = 256;
        int boost = throttle * pressure >> 12;
        int value = boost + (((4096 - throttle) * idle) >> 12);
        car->smoothedBoost = (car->smoothedBoost + value) / 2;

        if (car->boostRelease == 0) {
            if (input < 3584) {
                car->boostRelease = (car->boostGain - 6144) / 2;
                if (car->boostRelease > 4096)
                    car->boostRelease = 4096;
                else if (car->boostRelease <= 0)
                    car->boostRelease = 1;
            }
        } else if (car->boostRelease == -1) {
            if (input > 3840)
                car->boostRelease = 0;
        } else {
            car->boostRelease = -1;
        }
        car->boostGain = boost;
        if (boost >= limit)
            throttle = 4096;
        else
            throttle = (boost << 12) / limit;
        car->peakTurboRpm = car->turboRpms[0];
        if (car->peakTurboRpm < car->turboRpms[1])
            car->peakTurboRpm = car->turboRpms[1];
    }

    int output = computeThrottleOutput(car, throttle);
    if (engine->boostLimit) {
        int excess = car->boostGain - 3072;
        if (excess <= 0 || output <= 0) {
            car->boostLevel = 0;
        } else {
            int amount;
            if (output >= KGF(60))
                amount = excess;
            else {
                amount = output * ((4096 << 12) / KGF(60)) >> 12;
                amount = excess * amount >> 12;
            }
            amount = amount * amount >> 17;
            if (amount > 255)
                amount = 255;
            car->boostLevel = amount;
        }
    }
    return output;
}
