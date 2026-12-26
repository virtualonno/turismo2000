#ifndef CAR_STATE_H
#define CAR_STATE_H

#include "car_physics.h"
#include "car_spec.h"
#include "course.h"
#include "race_input.h"

class RaceContext;
struct RaceSimulation;

/* The moving state of a car. Numbers have 12 fraction bits unless noted. The coordinates
   are x, y on the ground and z upwards; angles have 4096 units to the turn. Pairs are
   front and rear, and the four wheels are front left, front right, rear left, rear right. */

/* What a wheel stands on, one of eight kinds. The tires raise dust on 2 to 5; of these only
   the last one has a sound. */
enum WheelSurface {
    SURFACE_ROAD = 0,
    SURFACE_KERB = 1,
    SURFACE_FIRST_DUSTY = 2,
    SURFACE_OFF_ROAD = 5,
    SURFACE_LAST_DUSTY = SURFACE_OFF_ROAD
};

enum WheelFlags {
    WHEEL_AIRBORNE = 1,
    WHEEL_BRAKING = 2,
    WHEEL_COUPLED = 4,              /* driven through the coupling */
    WHEEL_DRIVEN = 8
};

struct CarWheelState {
    int groundHeight;
    int height;
    int load;                       /* 0 off the ground */
    short steeringAngle;
    short unused14;
    short suspensionLength;         /* against the free spring, negative when compressed */
    short suspensionSpeed;
    int speed;                      /* of the tread */
    short acceleration;             /* of the last step */
    unsigned char surface, material;
    unsigned char dust;             /* strength of a new cloud of smoke or dust */
    unsigned char soundLevel;       /* squeal, or the noise of the kerb or the ground */
    unsigned char cloudDistance;    /* the way since the last cloud, 255 for a new one at once */
    unsigned char soundPitch;       /* on a kerb and off the road */
    short rotation;
    short unused34;
    short offset[3];                /* from the centre of gravity */
    short slipGain;
    int velocityX, velocityY;       /* of the car above the wheel, along the car */
    int grip;                       /* greatest force of the tire */
    short gripScale;
    short slipMagnitude;            /* for the tire wear of GT2, never read */
    short lateralSlip;
    unsigned char unused62, unused63;       /* cleared, never read */
    short groundSpeed;              /* 4096 at 50 m/s, and never more */
    short rippleHeight;
    short slip;
    short lateralLimit;
    int springForce, damperForce;
    short slipAngle;
    short slipStrength;
    int lateralForce, drivingForce, brakingForce;
    short brakeInput;
    unsigned char flags;
    unsigned char unused99;
    int unused100;                  /* cleared, never read */
    int unused104[2];
};

/* Per-step brake and drivetrain torques acting on one wheel. */
struct WheelDrive {
    int brakeForce;
    int drivingTorque, brakingTorque;
    int result;
    int unused16;
    signed char mode;
    unsigned char unused21;
    signed char direction;
    unsigned char unused23;
    short slip, coefficient;
    short sine, cosine;
};

enum CarControlMode { CONTROL_PLAYER = 0, CONTROL_AI = 2 };

enum DriveState { DRIVE_DISENGAGED, DRIVE_ENGAGED, DRIVE_ENGAGING, DRIVE_SHIFTING };

enum ShiftMode { SHIFT_AUTOMATIC, SHIFT_MANUAL };

enum { COLLISION_WALL = 1, COLLISION_CAR = 2 };

/* The nearest car on each side of a car. */
enum ProximitySide {
    PROXIMITY_FRONT,
    PROXIMITY_FRONT_LEFT, PROXIMITY_FRONT_RIGHT,
    PROXIMITY_LEFT, PROXIMITY_RIGHT,
    PROXIMITY_REAR_LEFT, PROXIMITY_REAR_RIGHT,
    PROXIMITY_REAR,
    PROXIMITY_COUNT
};

enum CarLapFlags {
    LAP_BACKWARDS = 1,
    LAP_BEFORE_START = 2,           /* went back over the start line of the first lap */
    LAP_PIT_REQUESTED = 8,
    LAP_IN_PIT_LANE = 16
};

enum AiDrivingMode {
    AI_MODE_NORMAL,
    AI_MODE_CRUISE,
    AI_MODE_PIT_ENTRY, AI_MODE_PIT_SERVICE, AI_MODE_PIT_EXIT,
    AI_MODE_GUIDED_STOP, AI_MODE_STRAIGHT_STOP,
    AI_MODE_STOPPED
};

/* What a car of the computer does at the end of its segment. */
enum CarSegmentState { SEGMENT_BRAKING = 3, SEGMENT_BRAKING_IN_CURVE = 4 };

/* When a car of the computer points the wrong way or has hit a wall. */
enum CarRecoveryState { RECOVERY_NONE, RECOVERY_BACKWARDS = 3, RECOVERY_FORWARDS = 4 };

enum { CONTACT_FRONT_CORNERS = 3, CONTACT_REAR_CORNERS = 12 };  /* of wallContactMask */

/* How the computer drives the cars of one CarGripGroup, from g_aiDriverSpecs. */
struct AiDriverSettings {
    short brakingScale;
    short speedScale;
    int speedBias;
    short steeringGain, throttleGain, brakeGain;
    short lookaheadScale;
    int minimumLookahead, maximumLookahead;     /* 16 fraction bits */
    short stabilityGain, stabilityThreshold;
    short tractionScale, tractionThreshold;
    int tractionGain;
    short frontGripShare;           /* of the grip that brakingScale counts on */
    short unused38;                 /* set to 4096, never read */
};

/* What the driver asks of the gearbox. */
struct GearRequest {
    signed char reverse;            /* to go backwards */
    signed char shift;              /* a gear up or down */
};

struct CarState {
    int corners[2][4][2];           /* x and y for the last two steps, see cornerBufferIndex */
    int position[3];
    int unused76;
    short axes[3][4];               /* forward, right, up */
    int unused104[2];
    int center[3];                  /* on the ground */
    int unused124;
    short groundAxes[3][4];
    int unused152[2];
    CarWheelState wheels[4];
    WheelDrive drives[4];
    GearRequest gearRequest;
    unsigned char unused738[14];
    int axleTorques[2];
    int previousEngineSpeed, targetEngineSpeed;     /* while the gear changes */
    int effectiveInverseMass;
    int rollingResistance;
    int ratioScale;
    short yawDeficit, lateralSlip;
    int suspensionScale;            /* from a height to a length along the suspension */
    int unused788[3];
    int springLengths[4];
    int springForces[4], damperForces[4];
    int motionDelta[4];             /* x, y, z and yaw of the step */
    int linePosition;               /* from the start line, 16 fraction bits */
    unsigned char carIndex;
    signed char controlMode;
    unsigned char disabled;
    unsigned char unused871;
    int courseSection;
    short lap;
    short clutchEngagement;
    short steeringAngle, steeringVelocity;
    short throttleInput, brakeInput, handbrakeInput;
    unsigned char unused890[2];
    unsigned char gear, driveState;
    unsigned char axlesLocked[2];
    unsigned char shiftTimer;
    unsigned char revLimiterActive;
    short boostGain;            /* or the last throttle, with GEARS_REGULATED and GEARS_VARIABLE */
    short turboRpms[2];
    int engineSpeed;
    int velocity[3];
    int axleSpeeds[2];
    unsigned char centerLocked;
    unsigned char collisionFlags;
    signed char wallSlideSpeed;     /* 2 for each metre per second along it, never read */
    unsigned char contactCorner;
    short wallImpact;
    unsigned char shiftMode;
    unsigned char unused935;
    short pitch, roll, yaw;
    short lateralLoad;
    int yawVelocity;
    short pitchVelocity, rollVelocity;
    short wallDirection[2];         /* along the wall that was hit; the car is on its left */
    unsigned int dustTotal;
    int speed, lateralSpeed;        /* along the car and across it */
    short rpm;
    unsigned short displayedSpeed;  /* hundredths of km/h */
    unsigned char sector;
    signed char airborne;
    unsigned char unused974;        /* cleared, never read */
    unsigned char cornerBufferIndex;
    short groundPitch, groundRoll;
    unsigned short lapTopSpeed;     /* hundredths of km/h */
    unsigned char penaltyFlags;
    unsigned char unused983;        /* cleared with penaltyFlags, never read */
    unsigned char finished;
    unsigned char fullThrottleLatch;    /* the throttle is pressed all the way, never read */
    unsigned char unused986[2];
    short countersteer;
    unsigned char unused990[2];
    int inverseTimeStep;
    short throttleDemand;
    short steeringLimitLeft, steeringLimitRight;
    unsigned char unused1002[2];
    int engineTorque, engineDrag;
    unsigned char countdownActive;
    unsigned char compressionMask;  /* bottomed wheels; the upper half: those of the last step */
    short aeroDrag;
    int aeroDownforces[2];
    int accelerations[2];
    int longitudinalForceAdjustment, lateralForceAdjustment;    /* by collisions */
    int driveForce;
    unsigned short heldImpact;
    short cameraYaw, cameraPitch;   /* behind the angles of the car */
    short impactTimer;              /* FRAME_RATE steps from an impact */
    short impactStrength;           /* 4096 at 90 km/h between two cars, 360 km/h into a wall */
    short smoothedBoost, boostRelease;
    unsigned short peakTurboRpm;
    short cameraReferenceYaw, cameraYawRate;
    short cameraReferencePitch, cameraPitchRate;
    signed char racePosition;
    unsigned char unused1069;
    short cameraAcceleration;
    unsigned char unused1072[3];
    unsigned char engineLevel, exhaustLevel, boostLevel;    /* for the sounds */
    unsigned char unused1078[6];
    short unused1084;               /* cleared, never read */
    unsigned char largeMotor, smallMotor;   /* of the controller */
    unsigned char wrongWayWarning;  /* the player drives backwards; never read */
    unsigned char wrongWayPriority;         /* protects the warning above from one without */
    short timeScale;                /* from the gaps between the cars */
    signed char steeringPercent;    /* for the display of GT2, never read */
    unsigned char launchThrottleActive;
    short throttleCut;              /* for the car ahead */
    signed char proximity[PROXIMITY_COUNT];     /* 2 right there, 1 partly */
    short slipstream, slipstreamBlend;
    int overlapCorrection[2];       /* force that pushes overlapping cars apart, kN */
    unsigned int lapStartTime;      /* the time at the finish once the race is over */
    unsigned char shortLookahead;
    unsigned char wallContactMask;
    unsigned char drivingMode;      /* AiDrivingMode */
    unsigned char unused1123;
    unsigned char recoveryState;    /* CarRecoveryState */
    unsigned char line, lineIndex;  /* EnemyLineKind, and its next point */
    unsigned char segment, nextSegment;         /* EnemyLineSegment or CarSegmentState */
    unsigned char lapFlags;
    unsigned short startDelay;
    int segmentSpeed, nextSegmentSpeed;
    int unused1140[3];
    CarPhysics physics;
    AiDriverSettings aiSettings;
    int unused2328[2];

    CarWheelState &getWheel(int index) { return wheels[index]; }
};

/* A car of the simulation. */
struct RaceVehicle {
    RaceContext *context;
    RaceSimulation *race;
    RaceCourse *course;
    RaceInput *input;               /* 0 if the computer drives */
    int timeStep;
    CarSpec spec;                   /* used nowhere: the cars take theirs from g_raceCarSpecs */
    CarState state;
    float position[3];              /* for drawing, with y upwards and z against the state's y */
    float previousPosition[3];
    float groundPosition[3];
    CourseHeightQuery probes[4];    /* under the wheels */

    CarState &getState() { return state; }
};

/* A vehicle as some loops hold it, which keeps the compiler from assuming what
   the pointer cannot reach. */
struct VehicleRef {
    RaceVehicle *vehicle;
    CarState *getState() const { return &vehicle->state; }
};

#endif
