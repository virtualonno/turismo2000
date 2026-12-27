/* Vehicle state reset, step orchestration, suspension/body integration, and render pose export. */
#include "c_library.h"
#include "car_simulation.h"

/* Zeroes an entire RaceVehicle simulation slot. */
void clearRaceVehicle(RaceVehicle *vehicle)
{
    memset(vehicle, 0, sizeof *vehicle);
}

/* The lap to show: the cars stand behind the line in lap 0. */
int getVehicleLap(RaceVehicle *vehicle)
{
    int lap = vehicle->state.lap;
    return lap > 0 ? lap : 1;
}

/* Runs step preparation, driver/AI control updates, and force evaluation for one vehicle. */
extern "C" void updateVehicleControlsAndForces(RaceVehicle *vehicle)
{
    prepareVehicleStep(vehicle);
    updateVehicleControls(vehicle);
    updateVehicleForces(vehicle);
}

/* Shifts previousPosition and converts Q12 body and ground centers to floating-point render coordinates. */
extern "C" void updateVehicleRenderPose(RaceVehicle *vehicle)
{
    /* The position lies right before the one of the last step. */
    float *previous = vehicle->previousPosition;
    for (int i = 2; i >= 0; --i, ++previous)
        *previous = previous[-3];

    int offset = vehicle->state.physics.centerOffset;
    int x = mulShift<12>(offset, vehicle->state.axes[0][0]);
    int z = mulShift<12>(offset, vehicle->state.axes[0][2]);
    int y = mulShift<12>(offset, vehicle->state.axes[0][1]);
    int groundX = mulShift<12>(offset, vehicle->state.groundAxes[0][0]);
    int groundZ = mulShift<12>(offset, vehicle->state.groundAxes[0][2]);
    int groundY = mulShift<12>(offset, vehicle->state.groundAxes[0][1]);
    const float unit = 1.0f / 4096.0f;
    vehicle->position[0] = (vehicle->state.position[0] - x) * unit;
    vehicle->position[1] = (vehicle->state.position[2] - z) * unit;
    vehicle->position[2] = -((vehicle->state.position[1] - y) * unit);
    vehicle->groundPosition[0] = (vehicle->state.center[0] - groundX) * unit;
    vehicle->groundPosition[1] = (vehicle->state.center[2] - groundZ) * unit;
    vehicle->groundPosition[2] = -((vehicle->state.center[1] - groundY) * unit);
}

/* Steps wheel offsets, surfaces, suspension, body integration, orientation axes, spin, render pose, and smoke. */
extern "C" void updateVehicleMotionAndOrientation(RaceVehicle *vehicle)
{
    CarState *car = &vehicle->state;
    computeWheelPlanarOffsets(car);
    updateWheelGroundSpeeds(car);
    updateWheelSurfaces(vehicle);
    updateSuspensionLengths(car);
    updateSuspensionForces(car);
    integrateBodyMotion(vehicle);
    correctExcessiveCompression(car);
    updateVehicleFeedback(vehicle);
    updateSmoothedYawAndPitch(car);
    computeWheelOffsets(car);
    buildOrientationAxesQ12(vehicle->state.axes[0], vehicle->state.axes[1], vehicle->state.axes[2],
                            vehicle->state.pitch, vehicle->state.roll, vehicle->state.yaw);
    updateGroundPoseFromWheels(car);
    updateWheelSpinAndAxleSpeeds(vehicle, car);
    updateVehicleRenderPose(vehicle);
    emitTireSmoke(vehicle);
}

/* The height of a wheel below the car, for drawing. */
extern "C" float getWheelVerticalOffset(RaceVehicle *vehicle, int wheel)
{
    return (vehicle->state.physics.suspensions[wheel >> 1].rideOffset
            - vehicle->state.wheels[wheel].suspensionLength) * (1.0f / 4096.0f);
}
