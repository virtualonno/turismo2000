#ifndef RACE_INPUT_H
#define RACE_INPUT_H

#ifdef __cplusplus
#pragma interface

#include "control.h"
#endif

/* What the driver asks of the car in one frame. With its flag a value is analog and runs
   to 4096, without it the value only says whether the button is pressed. */
struct DriverInput {
#ifdef __cplusplus
    enum {
        ANALOG_STEERING = 0x01,
        ANALOG_THROTTLE = 0x02,
        ANALOG_BRAKE = 0x04,
        CURVED_STEERING = 0x08,     /* the steering goes through g_steeringCurve */
        ANALOG_REVERSE = 0x10,
        ANALOG_HANDBRAKE = 0x20
    };
#endif

    short steering;                 /* positive to the left */
    short brake, throttle, reverse, handbrake;  /* reverse: the throttle for going backwards */
    unsigned char flags;
    signed char shift;              /* -1 down, 1 up */
};

#ifdef __cplusplus
/* The control of the player's car. It records what it reads, and plays the recording
   back in place of the controller for a replay. */
class RaceInput : public Control {
public:
    RaceInput();
    virtual ~RaceInput();

    void read(DriverInput *input);
    void setMotors(unsigned char *strengths);

    int isValid() { return this != 0; }
    void setPlayback(int value) { playback = value; }
    int getPlayback() { return playback; }
    void setVibration(int value) { vibration = value; }
    int getVibration() { return vibration; }

    int playback;
    int vibration;
};

void rewindRaceInputRecording(void);
int isRaceInputRecordingDone(int playback);
#endif

#endif
