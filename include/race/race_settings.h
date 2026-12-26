#ifndef RACE_SETTINGS_H
#define RACE_SETTINGS_H

enum CarControlMode { CONTROL_PLAYER = 0, CONTROL_AI = 2 };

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

/* The rules of a race, taken from g_defaultRaceSettings. */
struct RaceSettings {
    unsigned char startSpeed;           /* km/h, 0 for a standing start */
    unsigned char unused1[3];
    /* The cars of the computer by their CarGripGroup, in percent, where 0 stands for 100. */
    unsigned char aiFrontGrips[4], aiRearGrips[4];
    unsigned char aiSpeeds[4], aiBraking[4];
    /* The time of a car runs faster or slower by its gap to the player. The gaps are in
       metres, and those of the full effect in tens of metres. */
    unsigned char basePercent;
    unsigned char aiSpeedsAdd;          /* to the speed as km/h beyond 100 */
    unsigned char scaleByNeighbour;     /* the gap to the next car instead */
    unsigned char slowdownPercent, slowdownStart, slowdownFull;
    unsigned char boostPercent, boostStart, boostFull;
    unsigned char unused29[35];
};

extern RaceSettings g_defaultRaceSettings;

#endif
