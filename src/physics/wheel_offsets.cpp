#include "car_state.h"

extern "C" void computeWheelVerticalOffsets(CarState *car)
{
    CarPhysics *physics = &car->physics;

    int front = mulShift<12>(car->axes[0][2], physics->axleDistances[0]);
    int rear = mulShift<12>(car->axes[0][2], physics->axleDistances[1]);
    int frontSide = mulShift<12>(car->axes[1][2], physics->halfTracks[0]);
    int rearSide = mulShift<12>(car->axes[1][2], physics->halfTracks[1]);
    car->wheels[0].offset[2] = front - frontSide;
    car->wheels[1].offset[2] = frontSide + front;
    car->wheels[2].offset[2] = -rearSide - rear;
    car->wheels[3].offset[2] = rearSide - rear;
}

extern "C" void computeWheelPlanarOffsets(CarState *car)
{
    CarPhysics *physics = &car->physics;

    int frontX = mulShift<12>(car->axes[0][0], physics->axleDistances[0]);
    int frontY = mulShift<12>(car->axes[0][1], physics->axleDistances[0]);
    int rearX = mulShift<12>(car->axes[0][0], physics->axleDistances[1]);
    int rearY = mulShift<12>(car->axes[0][1], physics->axleDistances[1]);
    int frontSideX = mulShift<12>(car->axes[1][0], physics->halfTracks[0]);
    int frontSideY = mulShift<12>(car->axes[1][1], physics->halfTracks[0]);
    int rearSideX = mulShift<12>(car->axes[1][0], physics->halfTracks[1]);
    int rearSideY = mulShift<12>(car->axes[1][1], physics->halfTracks[1]);
    car->wheels[0].offset[0] = frontX - frontSideX;
    car->wheels[0].offset[1] = frontY - frontSideY;
    car->wheels[1].offset[0] = frontSideX + frontX;
    car->wheels[1].offset[1] = frontSideY + frontY;
    car->wheels[2].offset[0] = -rearSideX - rearX;
    car->wheels[2].offset[1] = -rearSideY - rearY;
    car->wheels[3].offset[0] = rearSideX - rearX;
    car->wheels[3].offset[1] = rearSideY - rearY;
}

extern "C" void computeWheelOffsets(CarState *car)
{
    computeWheelVerticalOffsets(car);
    computeWheelPlanarOffsets(car);
}
