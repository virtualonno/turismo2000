#pragma implementation "race_input.h"

/* Converts controller state to per-frame driver input and records replays. */
#include "race_input.h"

enum { RECORDING_LENGTH = (2 * 60 + 1) * 60 };       /* frames: two minutes and a second */

struct RaceInputRecording {
    int position, count;
    DriverInput records[RECORDING_LENGTH];
};
static RaceInputRecording g_raceInputRecording;

/* Restarts playback or recording at the first frame. */
void rewindRaceInputRecording()
{
    g_raceInputRecording.position = 0;
}

static DriverInput g_emptyRaceInputRecord __attribute__((section(".data"), aligned(8))) = { 0 };

/* Appends one frame to the bounded race-input recording. */
void recordRaceInput(const DriverInput *input)
{
    if (g_raceInputRecording.position < RECORDING_LENGTH) {
        g_raceInputRecording.records[g_raceInputRecording.position++] = *input;
        g_raceInputRecording.count = g_raceInputRecording.position;
    }
}

/* Returns the next recorded frame, or the neutral fallback after the end. */
DriverInput *readRecordedRaceInput()
{
    if (g_raceInputRecording.position >= g_raceInputRecording.count)
        return &g_emptyRaceInputRecord;
    return &g_raceInputRecording.records[g_raceInputRecording.position++];
}

/* Reports whether recording or replay playback has reached its end. */
int isRaceInputRecordingDone(int playback)
{
    if (!playback) {
        if (g_raceInputRecording.position >= RECORDING_LENGTH)
            return 1;
        return 0;
    }
    return g_raceInputRecording.position == g_raceInputRecording.count;
}

/* Constructs a controller adapter; Control supplies the pad state. */
RaceInput::RaceInput()
{
}

/* The controller adapter owns no resources. */
RaceInput::~RaceInput()
{
}

/* Expands an 8-bit pressure reading to the 0..256 input range. */
int scalePadPressure(unsigned char pressure)
{
    int value = pressure * 2;
    if (value >= 256)
        value = 256;
    return value;
}

/* Converts the current pad or replay frame into driver controls. */
void RaceInput::read(DriverInput *input)
{
    input->flags = 0;
    input->steering = 0;
    input->throttle = 0;
    input->brake = 0;
    input->handbrake = 0;
    input->shift = 0;
    input->reverse = 0;
    if (!this)
        return;

    if (!playback) {
        int buttons = this->buttons;
        switch (mode) {
        case CONTROL_DIGITAL:
            input->flags = 0;
            input->steering = (buttons & BUTTON_LEFT) ? 2 : (buttons & BUTTON_RIGHT) ? -2 : 0;
            input->throttle = (buttons >> 6) & 1;
            input->brake = (buttons >> 7) & 1;
            input->handbrake = (buttons >> 5) & 1;
            input->reverse = (buttons >> 4) & 1;
            input->shift = (buttons & BUTTON_L2) ? -1 : (buttons >> 1) & 1;
            break;
        case CONTROL_PRESSURE: {
            input->flags = DriverInput::ANALOG_STEERING | DriverInput::ANALOG_THROTTLE
                         | DriverInput::ANALOG_BRAKE | DriverInput::ANALOG_REVERSE
                         | DriverInput::ANALOG_HANDBRAKE;
            int left = scalePadPressure(analog[ANALOG_LEFT]);
            int right = scalePadPressure(analog[ANALOG_RIGHT]);
            int x;
            if (!left && !right)
                x = g_stickResponse[analog[ANALOG_LEFT_STICK_X]] * 2;
            else
                x = right - left + 256;
            input->steering = (256 - x) * 16;
            input->throttle = scalePadPressure(analog[ANALOG_CROSS]) * 16;
            input->brake = scalePadPressure(analog[ANALOG_SQUARE]) * 16;
            input->reverse = scalePadPressure(analog[ANALOG_TRIANGLE]) * 16;
            input->handbrake = scalePadPressure(analog[ANALOG_CIRCLE]) * 16;
            input->shift = (buttons & BUTTON_L2) ? -1 : (buttons >> 1) & 1;
            break;
        }
        }
        recordRaceInput(input);
    } else {
        *input = *readRecordedRaceInput();
    }
}

/* Sends the requested motor strengths when vibration is enabled. */
void RaceInput::setMotors(unsigned char *strengths)
{
    if (!this || playback || !vibration)
        return;

    int small = strengths[0];
    int large = strengths[1];
    if (small < 0)
        small = -small;
    if (large < 0)
        large = -large;
    if (small > 255)
        small = 255;
    if (large > 255)
        large = 255;
    if (getActuatorCount() == 1) {
        if (!small)
            small = large > 96;
        large = small;
        small = 64;
    }
    setMotor(0, small);
    setMotor(1, large);
}
