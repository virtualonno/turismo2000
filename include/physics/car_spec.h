#ifndef CAR_SPEC_H
#define CAR_SPEC_H

/* The specification of a car as the game data holds it, in small numbers and everyday
   units. buildCarPhysicsFromSpec turns it into the parameters of the simulation, where a
   value of 0 often stands for the usual one. Pairs are front and rear. */

enum { CAR_SPEC_SURFACE_COUNT = 8, CAR_SPEC_TORQUE_POINTS = 16 };

enum DriveLayout {
    LAYOUT_FRONT_ENGINE,
    LAYOUT_FRONT_DRIVE,
    LAYOUT_ALL_WHEEL_DRIVE,
    LAYOUT_MID_ENGINE,
    LAYOUT_REAR_ENGINE
};

/* Grip in half percent by the slip angle, where 255 is a quarter turn. */
struct CarSpecSlipAngleCurve {
    unsigned char count;
    unsigned char angles[8], grips[8];
};

/* The same by the slip ratio, where 255 is a locked or a spinning wheel. */
struct CarSpecSlipRatioCurve {
    unsigned char count;
    unsigned char slips[6];
    unsigned char longitudinalGrips[6], lateralGrips[6];
};

/* 4-point grip curve (loads in 20 kg/m of tire width, or camber angles where 255 = 20 deg). */
struct CarSpecGripCurve {
    unsigned char count;
    unsigned char inputs[4];
    unsigned char grips[4];             /* half percent */
};

struct CarSpecSuspension {
    unsigned char springRate;           /* 10 to 255 between the two limits */
    unsigned char antiRoll, bumpRate;
    unsigned char unsprungMass;         /* 0.25 kg */
    unsigned char bound[4], rebound[4];     /* two points each: speed in cm/s, force in 5 kgf */
};

struct CarSpecTurbo {
    unsigned char rpm;                  /* hundreds, of the highest boost */
    unsigned char peak;                 /* tenths */
    unsigned char response;             /* tenths */
};

struct CarSpec {
    char code[8];                       /* as in Gran Turismo 2, such as "m2g6n" */
    short frontExtent, rearExtent;      /* mm */
    short width, height;                /* mm */
    short wheelbase;                    /* mm */
    unsigned char frontWeight;          /* percent */
    unsigned char minimumRpm;           /* tens */
    short tracks[2];                    /* mm */
    short gearRatios[8];                /* thousandths, reverse first */
    short finalDriveRatio;              /* thousandths */
    unsigned char gearCount;
    unsigned char engineInertia;        /* 0.01 kg m2 */
    unsigned char engineBrakeTorque;    /* kgfm */
    unsigned char boostLimit;           /* tenths */
    unsigned char brakeSlipGains[2];    /* tenths */
    unsigned char unused48;
    unsigned char redlineRpm;           /* hundreds */
    unsigned char maximumRpm;           /* hundreds */
    unsigned char unused51;
    unsigned char torqueRpms[CAR_SPEC_TORQUE_POINTS];   /* hundreds */
    unsigned char steeringPointCount;
    unsigned char steeringSpeeds[6];    /* km/h */
    unsigned char steeringAngles[6];    /* fifths of a degree */
    unsigned char centerDifferential;   /* with all wheels driven: added to DRIVE_FRONT_VISCOUS */
    unsigned char unused82[4];
    unsigned char torquePointCount;
    unsigned char yawInertia, pitchInertia, rollInertia;    /* 100 kg m2 */
    short mass;                         /* kg */
    unsigned char unused92;
    unsigned char idleRpm;              /* tens */
    unsigned char steeringAngle;        /* degrees */
    unsigned char countersteeringAngle;     /* degrees */
    unsigned char brakeStrength[2];     /* 10 kgfm */
    unsigned char drag;                 /* percent */
    unsigned char handbrakeStrength;    /* 10 kgfm */
    unsigned char wheelInertia[2];      /* 0.25 kg m2 */
    unsigned char rimDiameters[2];      /* inches */
    unsigned char tireWidths[2];        /* cm, less a half */
    unsigned char tireAspects[2];       /* 5 percent */
    unsigned char cambers[2];           /* tenths of a degree */
    struct CarSpecSuspension suspensions[2];
    unsigned char tireGrips[2];         /* percent */
    unsigned char downforces[2];        /* percent */
    unsigned char driveLayout;
    unsigned char shiftTorque;          /* kgfm */
    unsigned char unused140[2];
    struct CarSpecSlipAngleCurve slipAngleCurves[2];
    struct CarSpecSlipRatioCurve slipRatioCurves[2][2];        /* driven, then braked */
    unsigned char unused252[26];
    unsigned char rideHeights[2];       /* mm */
    unsigned char steeringRate;         /* tens of degrees per second */
    unsigned char frontTorque;          /* percent, with all wheels driven */
    struct CarSpecGripCurve loadCurves[2];
    struct CarSpecGripCurve camberCurves[2];
    unsigned short torques[CAR_SPEC_TORQUE_POINTS];     /* hundredths of kgfm */
    unsigned char unused350[26];
    struct CarSpecTurbo turbos[2];
    unsigned char gripPercents[2];
    unsigned char unused384[2];
    unsigned char shaftInertia[2];      /* 0.25 kg m2 */
    char differentials[2];              /* a letter, see DifferentialType */
    unsigned char preloads[2];          /* kgfm for most of the types */
    unsigned char accelerationLocks[2], decelerationLocks[2];   /* percent for most of them */
    unsigned char damperPercents[2];
    unsigned char toes[2];              /* 128 is straight ahead */
    unsigned char unused400[2];
    unsigned char surfaceGrips[CAR_SPEC_SURFACE_COUNT];     /* percent */
    unsigned char unused410[2];
    unsigned char boostModes[2];        /* of the turbos */
    unsigned char bumpTravels[2], reboundTravels[2];    /* mm */
    unsigned char tractionScale;        /* tenths */
    unsigned char tractionBias;         /* percent */
    unsigned char tractionGain;         /* tenths */
    unsigned char stabilityGain, stabilityThreshold;  /* percent */
    unsigned char unused423[3];
    unsigned char gearsAdjustable;
    unsigned char gearTopSpeed;         /* tens of km/h that the gears are spread over */
    unsigned char lowTorqueScale;       /* percent, 0 for 100 */
    unsigned char unused429;
    unsigned short torqueScale;         /* thousandths, or hundredths below 256 */
    unsigned short highTorqueScale;     /* thousandths */
    unsigned char unused434[14];
};

/* The steps between the gears in half percent, each at 400 and at 150 km/h. */
struct GearSpacing {
    unsigned char step[2];              /* below the top gear */
    unsigned char change[2];            /* from one step to the next */
    unsigned char first[2];             /* once more for the first gear */
};

/* How a computer driver drives, in percent unless noted. */
struct AiDriverSpec {
    unsigned char braking, speed;
    unsigned char speedBias;                            /* km/h beyond 100 */
    unsigned char steeringGain, throttleGain, brakeGain;
    unsigned char lookaheadSpeed;                       /* 2 km/h, at the longest lookahead */
    unsigned char minimumLookahead, maximumLookahead;   /* metres */
    unsigned char stabilityGain, stabilityThreshold;
    unsigned char tractionScale;                        /* tenths */
    unsigned char tractionThreshold;
    unsigned char tractionGain;                         /* tenths */
    unsigned char frontGripShare;
    unsigned char unused15;
};

/* For each car the usual one and the racing one; the last two are empty ("-null"). */
extern struct CarSpec g_raceCarSpecs[14];
extern struct GearSpacing g_gearSpacings[3];           /* for 5, 6 and 7 gears */
extern struct AiDriverSpec g_aiDriverSpecs[5]; /* for each CarGripGroup, and one for dirt */

#endif
