#include "car_state.h"

/* Puts the four corners of the body into the current corner buffer. */
extern "C" void computeCarWorldCorners(CarState *car)
{
    CarPhysics *physics = &car->physics;
    int index = car->cornerBufferIndex;
    int angle = car->yaw & 4095;
    int sinYaw = g_sineTable[angle];
    int cosYaw = g_cosineTable[angle];
    int frontX = -mulShift<12>(physics->frontExtent, sinYaw);
    int frontY = mulShift<12>(physics->frontExtent, cosYaw);
    int rearX = -mulShift<12>(physics->rearExtent, sinYaw);
    int rearY = mulShift<12>(physics->rearExtent, cosYaw);
    int halfWidthX = mulShift<13>(physics->width, cosYaw);
    int halfWidthY = mulShift<13>(physics->width, sinYaw);

    car->corners[index][0][0] = car->position[0] - halfWidthX + frontX;
    car->corners[index][0][1] = car->position[1] - halfWidthY + frontY;
    car->corners[index][1][0] = car->position[0] + halfWidthX + frontX;
    car->corners[index][1][1] = car->position[1] + halfWidthY + frontY;
    car->corners[index][2][0] = car->position[0] - halfWidthX - rearX;
    car->corners[index][2][1] = car->position[1] - halfWidthY - rearY;
    car->corners[index][3][0] = car->position[0] + halfWidthX - rearX;
    car->corners[index][3][1] = car->position[1] + halfWidthY - rearY;
}

void copyCurrentCornersToPrevious(CarState *car)
{
    int src = car->cornerBufferIndex;
    int destination = 1 - src;
    for (int i = 0; i < 4; i++) {
        car->corners[destination][i][0] = car->corners[src][i][0];
        car->corners[destination][i][1] = car->corners[src][i][1];
    }
}
