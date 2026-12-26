#ifndef CAR_SIMULATION_H
#define CAR_SIMULATION_H

#include "car_spec.h"
#include "car_state.h"
#include "fixed_point.h"

/* The step of one car, in the order of its parts. */

extern "C" {
/* race_gaps.cpp */
void updateVehicleTimeStep(RaceVehicle *vehicle);

/* aero.cpp */
int computeDynamicPressure(int speed);
int computeDragForce(int area, int pressure);
int computeDownforce(int area, int pressure);
void updateAerodynamicForces(RaceVehicle *vehicle, CarState *car);

/* tire_response.cpp */
short computeWheelSlipAngle(short *strength, int x, int y);
void updateWheelSlipAnglesAndWeights(CarState *car);
void prepareVehicleStep(RaceVehicle *vehicle);

/* wheel_direction.cpp */
void updateWheelSteerDirections(CarState *car);
void computeMotionDelta(RaceVehicle *vehicle, CarState *car);
void computeScaledMotionDelta(RaceVehicle *vehicle, CarState *car, int *delta, int weight);
void updateVehicleForces(RaceVehicle *vehicle);

/* steering_assist.cpp */
void updateDrivingAids(RaceVehicle *vehicle);
int computeThresholdFalloff(int value, int scale, int threshold);

/* wheel_contact_gain.cpp, wheel_slip.cpp */
void applyTractionControl(CarState *car, int gain, int threshold, int reduction);
void applyBrakeControl(CarState *car, int gain, int threshold);

/* gear_shift.cpp */
void setCarGear(CarState *car, int gear);
int selectGearForSpeed(CarState *car, int speed);
int determineNextGear(CarState *car, GearRequest *request);   /* -1 to keep the gear */

/* engine_limits.cpp, engine_performance.cpp */
int computeThrottleOutput(CarState *car, int throttle);
int computeEngineOutput(RaceVehicle *vehicle, CarState *car, int throttle);
int evaluateTurboBoostClamped(EngineCurve *engine, short firstRpm, short secondRpm);

/* drivetrain.cpp */
int computeGearedEngineSpeed(CarState *car);

/* differential.cpp */
void computeWheelReactionForces(CarState *car);
void applySteeringBiasedLsdTorque(CarState *car);
void updateAxleDriveTorques(RaceVehicle *vehicle, CarState *car);
void updateWheelDifferentials(RaceVehicle *vehicle, CarState *car);

/* suspension.cpp, suspension_motion.cpp */
int applyPitLift(RaceVehicle *vehicle, CarState *car);
void correctExcessiveCompression(CarState *car);
void updateVehicleControlsAndForces(RaceVehicle *vehicle);
void updateVehicleRenderPose(RaceVehicle *vehicle);
void updateVehicleMotionAndOrientation(RaceVehicle *vehicle);
float getWheelVerticalOffset(RaceVehicle *vehicle, int wheel);

/* wheel_motion.cpp, wheel_offsets.cpp, wheel_magnitude.cpp, body_corners.cpp */
void updateGroundPoseFromWheels(CarState *car);
void computeWheelOffsets(CarState *car);
void computeWheelVerticalOffsets(CarState *car);
void computeWheelPlanarOffsets(CarState *car);
void updateWheelGroundSpeeds(CarState *car);
void computeCarWorldCorners(CarState *car);

/* angle_step.cpp */
void updateSmoothedYawAndPitch(CarState *car);

/* course_sweep.cpp, collision_step.cpp, car_proximity.cpp */
int probeCornerWallHits(RaceCourse *course, CarState *car, int *fraction, int *corner);
int advanceAndTestWallContact(RaceVehicle *vehicle, int *delta, int *remaining, int mode);
void resolveWallImpact(RaceVehicle *vehicle, int *delta, int time, int mode);
void resetCarProximityState(CarState *car);
int updateCarPairProximity(CarState *car1, CarState *car2);

/* steering_feedback.cpp */
void updateVehicleFeedback(RaceVehicle *vehicle);
void updateVehicleVibration(RaceVehicle *vehicle);

/* vehicle_init.cpp */
void setCarWrongWayWarning(CarState *car, int value, int priority);
void setVehicleWrongWayWarning(RaceVehicle *vehicle, int value, int priority);
void setCarShiftMode(CarState *car, int shiftMode);
int placeVehicleOnCourseGround(RaceVehicle *vehicle, int section, int x, int y, int z,
                               int heading);
void initializeCarSpeedAndDrivetrain(CarState *car, int speed);     /* km/h */
int initializeRaceVehicle(RaceVehicle *vehicle, CarSpec *spec, int section, int x, int y, int z,
                          int heading, int controlMode, int shiftMode, int disabled, int options,
                          int index, int unused, RaceSimulation *race, RaceContext *context);

/* ai_driver.cpp, ai_line_control.cpp */
void updateSpeedBasedClutch(CarState *car);
void setCarCourseLine(RaceSimulation *race, CarState *car, int line);
void syncCarCourseLine(RaceSimulation *race, CarState *car);
int setCarDrivingMode(RaceSimulation *race, CarState *car, int mode);
void updateAiDriver(RaceVehicle *vehicle, DriverInput *input);

/* vehicle_stubs.cpp: what GT2 asked of its race modes */
int getCarModeRuleClass(CarState *car);
int isCarInTimedMode(void);
int isOutsideTimedModes(void);

/* model_setup.cpp */
void buildCarPhysicsForModel(CarPhysics *physics, int model);
}

void updateTireGrip(CarState *car);
void updateLongitudinalSlipRatios(CarState *car);
void updateDrivetrainAndTireForces(RaceVehicle *vehicle, CarState *car);
int findPeakFrontLateralForceAngle(CarPhysics *physics);
int computeSpeedDifferenceGain(int speed);
void updateSuspensionLengths(CarState *car);
void updateSuspensionForces(CarState *car);
int raiseCarToHeight(CarState *car, int offset);
void updateWheelSurfaces(RaceVehicle *vehicle);
void integrateBodyMotion(RaceVehicle *vehicle);
void computeWheelVelocities(CarState *car);
void updateLocalAndWheelVelocities(CarState *car);
void updateWheelAndAxleSpeeds(CarState *car);
void updateWheelSpinAndAxleSpeeds(RaceVehicle *vehicle, CarState *car);
void copyCurrentCornersToPrevious(CarState *car);
void clearRaceVehicle(RaceVehicle *vehicle);
int getVehicleLap(RaceVehicle *vehicle);            /* at least 1 */
void emitTireSmoke(RaceVehicle *vehicle);
void updateVehicleControls(RaceVehicle *vehicle);
void setCarControlMode(CarState *car, int mode);
int getRaceModeRuleClass(void);

/* How the steering wheel and the pedals follow the buttons. */
extern int g_steerErrorGain, g_steerVelocityDamping, g_steerCenteringGain;
extern short g_pedalRates[6];       /* throttle, brake and handbrake, each up and down */
/* From an analog stick to the steering. */
extern CurveShort g_steeringCurve;

#endif
