#include "car_state.h"

/* Anti-lock brakes and stability control. A wheel that slips beyond its best grip eases its
   brake, and the outer wheels do so earlier while the car turns less than its steering asks.
   When the car slides, the brake of the outer front wheel works against the spin. */
extern "C" void applyBrakeControl(CarState *car, int gain, int threshold)
{
    CarPhysics *physics = &car->physics;
    int slipLimits[4];
    int percent = 100;
    slipLimits[0] = slipLimits[1] = physics->tires[0].slipForces.brakingPeak;
    slipLimits[2] = slipLimits[3] = physics->tires[1].slipForces.brakingPeak;
    int share = car->yawDeficit;
    if (share) {
        share = 4096 - share * percent / 100;
        if (share < 0)
            share = 0;
        if (car->yawVelocity > 0) {
            slipLimits[1] = share * slipLimits[1] >> 12;
            slipLimits[3] = share * slipLimits[3] >> 12;
        } else {
            slipLimits[0] = share * slipLimits[0] >> 12;
            slipLimits[2] = share * slipLimits[2] >> 12;
        }
        for (int i = 0; i < 4; ++i)
            if (slipLimits[i] > 4096)
                slipLimits[i] = 4096;
    }
    if (gain) {
        int delta = car->lateralSlip;
        delta -= threshold;
        if (delta > 0) {
            delta = gain * delta >> 9;
            CarWheelState *w = car->yawVelocity > 0 ? &car->wheels[1] : &car->wheels[0];
            int value = w->brakeInput + delta;
            if (value > 4096)
                value = 4096;
            w->brakeInput = value;
        }
    }
    for (int i = 0; i < 4; ++i) {
        CarWheelState *w = &car->wheels[i];
        int factor = physics->inverseBrakeForces[i >> 1];
        int scale = physics->brakeSlipGains[i >> 1];
        int load = w->grip * factor >> 12;
        scale = w->slipGain * scale >> 12;
        if (!w->brakeInput)
            continue;
        int ratio = load * (4096 - ((w->slip - slipLimits[i]) * scale >> 12)) >> 12;
        if (ratio < 0)
            ratio = 0;
        else if (ratio > 4096)
            ratio = 4096;
        ratio = ratio * w->brakeInput >> 12;
        if (!ratio)
            ratio = 1;
        w->brakeInput = ratio;
    }
}
