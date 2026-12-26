#ifndef CAR_PHYSICS_H
#define CAR_PHYSICS_H

#include "fixed_point.h"

/* The parameters of a car in the simulation, made from its CarSpec. Numbers have 12
   fraction bits unless noted. The units are metres, seconds, tonnes and kN; a turn has
   4096 angle units and engine speeds are in turns per second. Pairs are front and rear. */

enum {
    GRAVITY = 0x9ccd,               /* 9.8 */
    KGF_SCALE = GRAVITY * 4,        /* from kgf to a force with 12 more fraction bits */
    TWO_PI = 25736,
    INVERSE_TWO_PI = 652,
    FRAME_RATE = 60,                /* steps of the simulation in a second */
    FRAME_TIME = 65536 / FRAME_RATE /* the length of a step, 16 fraction bits */
};
#define KGF(n) ((n) * 392 / 10)     /* a force in kgf, or a torque in kgfm */
#define RPM(n) (((n) << 12) / 60)   /* an engine speed */

enum BoostMode { BOOST_FALLING, BOOST_RISING, BOOST_LINEAR };

struct EngineCurve {
    CurveInt torque;
    int speeds[16], torques[16];
    unsigned short maximumRpm, minimumRpm;
    int brakeSlope;                 /* engine torque drag against rotational speed */
    /* The two turbos. */
    short boostRpms[2];
    short boostPeaks[2];
    int boostResponses[2];
    int boostFalloffs[2];
    short boostLimit;               /* 0 without a turbo */
    unsigned char boostModes[2];
};

/* Force over the speed v: base + scale * sqrt(v - offset). */
struct DamperCurve {
    int offset, base, scale;
};

/* Lengths of the suspension count from the free spring and are negative when it is
   compressed. */
struct CarSuspension {
    short bumpStart;                /* where the bump stop begins to push */
    short minimumLength, maximumLength;
    short unused6;
    short rideOffset;               /* from the length to the height of the wheel */
    short restLength;
    int springRate;
    DamperCurve bound, rebound;
    int antiRoll;
    int bumpRate;
    short unsprungMass, unsprungWeight;
};

/* By the slip ratio, which is negative for a spinning wheel. */
struct TireSlipForces {
    short longitudinal[12];
    short drivingPeak, brakingPeak;     /* slip ratios of the greatest force */
    CurveShort lateralCurve;        /* what is left of the lateral force */
    short lateral[12];
};

struct CarTire {
    short gripScale;
    short unused2;
    CurveShort slipAngleCurve;      /* lateral force */
    short slipAngles[8], slipAngleForces[8];
    CurveShort longitudinalCurve;
    short slips[12];                /* of both curves */
    TireSlipForces slipForces;
    CurveInt loadCurve;             /* greatest force */
    int loads[4], loadForces[4];
    CurveShort camberCurve;
    short camberAngles[4], camberFactors[4];
};

enum DriveType {
    DRIVE_REAR,
    DRIVE_FRONT,
    DRIVE_FRONT_VISCOUS,            /* a viscous coupling drives the rear wheels */
    DRIVE_ALL,
    DRIVE_REAR_CLUTCH,              /* a clutch drives the front wheels when the rear ones slip */
    DRIVE_REAR_CONTROLLED,          /* the same, by the difference in speed */
    DRIVE_ALL_LOCKING
};

/* In the order of their letters in a CarSpec, see g_differentialTypeCodes. */
enum DifferentialType {
    DIFFERENTIAL_FREE,              /* f: the axle is not driven */
    DIFFERENTIAL_RIGID,             /* r */
    DIFFERENTIAL_NORMAL,            /* n */
    DIFFERENTIAL_MECHANICAL,        /* m: a limited slip */
    DIFFERENTIAL_HELICAL,           /* h: the same */
    DIFFERENTIAL_VISCOUS,           /* v */
    DIFFERENTIAL_YAW,               /* y: turns the car by the torque of its wheels */
    DIFFERENTIAL_TORQUE,            /* t: the same, with a share of the torque as its limit */
    DIFFERENTIAL_TYPES
};

/* Two counts of gears have a meaning of their own. */
enum { GEARS_REGULATED = 1, GEARS_VARIABLE = 2 };

struct CarTransmission {
    unsigned char driveType;
    unsigned char unused1;
    unsigned char gearCount;
    unsigned char drivenAxle;
    short torqueSplit;              /* front share */
    short couplingLimit;
    short engineInertia;            /* kg m2, 6 fraction bits */
    unsigned char differentials[2];
    int preloads[2];
    int accelerationLocks[2], decelerationLocks[2];
    unsigned short idleRpm, redlineRpm;
    unsigned short downshiftRpms[6];    /* into gear i + 1 */
    int ratios[8];                  /* With the final drive, reverse first. With GEARS_VARIABLE
                                       the third one is the lowest share of the second. */
    int wheelRatios[8];             /* engine speed by the speed of the car */
    short tireRadii[2], inverseTireRadii[2];
    short tireWidths[2], tireHeights[2];
    short shiftTorque;              /* torque driving crankshaft speed during gear engagement */
    short engagementTorque;         /* that the clutch can take */
    int wheelScales[2];             /* torque to acceleration of a free wheel */
    int inertias[2];                /* of wheels and shafts, like engineInertia */
    int inverseInertia;
    int inverseEngineInertia;       /* torque to turns per second, by the second */
    short wheelMasses[2];
};

/* Drivetrain traction groups by how drive torque uses tire grip. */
enum CarGripGroup { GRIP_REAR_DRIVE, GRIP_FRONT_DRIVE, GRIP_ALL_DRIVE, GRIP_CONTROLLED_DRIVE };

struct CarPhysics {
    int frontExtent, rearExtent;
    short width, height;
    short axleDistances[2];         /* from the centre of gravity */
    short wheelbase;
    short track;                    /* mean of the two by weight */
    short rearWeight, frontWeight;  /* shares */
    short halfTracks[2];
    unsigned char options;
    unsigned char gripGroup;        /* CarGripGroup */
    short lateralTransfer, longitudinalTransfer;    /* of the load */
    short centerHeight;
    short axleHeights[2];
    short mass, inverseMass;
    short inverseSprungMass;
    short centerOffset;             /* of the centre of gravity behind the middle of the axles */
    int peakGripForce;
    short inversePeakGripForce, inverseGrip;
    short steeringAngle;            /* unused, the curve below decides */
    short countersteeringAngle;     /* the greatest one against a slide */
    CurveShort steeringCurve;       /* angle by km/h with 7 fraction bits */
    short steeringSpeeds[6], steeringAngles[6];
    short peakSlipAngle;            /* of the front tires */
    short steeringRate;
    short innerSteeringScale, outerSteeringScale;
    int inverseYawInertia;
    int pitchGains[2], rollGains[2];
    EngineCurve engine;
    CarSuspension suspensions[2];
    CarTire tires[2];
    int topSpeed;
    short surfaceGrips[8], inverseSurfaceGrips[8];  /* 8 fraction bits */
    short cambers[2], toes[2];
    CarTransmission transmission;
    int brakeTorques[2];
    int handbrakeTorque;
    int brakingDistanceScale;       /* with the brakes as the limit */
    int brakeSlipGains[2];          /* how much a slipping wheel eases its brake */
    short inverseBrakeForces[2];
    int weight;
    int sprungWeights[2];
    int dragArea;
    int downforceAreas[2];
    short lateralWear[2], slipWear[2];      /* of the tires as in GT2, never read */
    int tractionGain;
    short tractionScale, tractionBias;
    short stabilityGain, stabilityThreshold;
    int unused1124[3];
};

#endif
