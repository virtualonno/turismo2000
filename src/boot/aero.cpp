#include "car_simulation.h"
#include "environment.h"

/* The square of the speed by 1024, which stands for the thousand from N to kN. The areas hold
   the rest of the formula. */
extern "C" int computeDynamicPressure(int speed)
{
    int magnitude = speed;
    if (speed < 0)
        magnitude = -speed;
    magnitude >>= 5;
    return (magnitude * magnitude) >> 12;
}

extern "C" int computeDragForce(int area, int pressure)
{
    return (area * pressure) >> 12;
}

extern "C" int computeDownforce(int area, int pressure)
{
    return (area * pressure) >> 12;
}

extern "C" void updateAerodynamicForces(RaceVehicle *vehicle, CarState *car)
{
    CarPhysics *physics = &car->physics;
    int pressure = computeDynamicPressure(car->speed);
    if (car->slipstream) {
        car->slipstreamBlend += (car->slipstream * vehicle->timeStep) >> 16;
        if (car->slipstreamBlend > 4096)
            car->slipstreamBlend = 4096;
    } else {
        car->slipstreamBlend -= vehicle->timeStep / 64;
        if (car->slipstreamBlend < 0)
            car->slipstreamBlend = 0;
    }
    int scale = g_slipstreamForceShare +
                (((4096 - g_slipstreamForceShare) * (4096 - car->slipstreamBlend)) >> 12);
    pressure = (scale * pressure) >> 12;
    int drag = computeDragForce(physics->dragArea, pressure);
    if (car->speed >= 0)
        drag = -drag;
    car->aeroDrag = drag;
    int *dst = car->aeroDownforces;
    int *src = physics->downforceAreas;
    for (int i = 1; i >= 0; i--)
        *dst++ = computeDownforce(*src++, pressure);
}
