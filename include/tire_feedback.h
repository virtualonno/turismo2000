#ifndef TIRE_FEEDBACK_H
#define TIRE_FEEDBACK_H

/* How much sound (skid) and how much smoke or dust the sliding of a tire makes. The gains
   are in percent, the results go up to 255. Pairs are for the road and off the road. */
struct TireFeedback {
    unsigned char skidScale, skidCap;       /* by the speed across the tire */
    unsigned char skidBrake, skidDrive, skidSlipCap, skidBias;  /* by the slip ratio */
    unsigned char skidMax, skidMin;
    unsigned char skidSpeed;                /* off the road, by the speed */
    unsigned char unused9[3];
    unsigned char angleScale[2], angleCap[2];                   /* by the slip angle */
    unsigned char dustBrake[2], dustDrive[2], dustSlipCap[2], dustBias[2];
    unsigned char dustMax[2], dustMin[2];
    unsigned char interval[2];              /* the way between two clouds, 1.2 cm */
    unsigned char dustSpeed, dustSpeedCap;
    unsigned char unused32[8];
};

extern struct TireFeedback g_tireFeedbackTable;

#endif
