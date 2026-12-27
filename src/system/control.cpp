/* Logical Control state update, digital-to-analog synthesis, actuator control, and input accessors. */
#include "control.h"

Control::~Control()
{
}

/* Controllers without pressure report half of it for every pressed button. */
void Control::update()
{
    if (mode == CONTROL_PRESSURE)
        return;

    analog[ANALOG_LEFT] = (buttons & BUTTON_LEFT) ? 128 : 0;
    analog[ANALOG_RIGHT] = (buttons & BUTTON_RIGHT) ? 128 : 0;
    analog[ANALOG_UP] = (buttons & BUTTON_UP) ? 128 : 0;
    analog[ANALOG_DOWN] = (buttons & BUTTON_DOWN) ? 128 : 0;
    analog[ANALOG_TRIANGLE] = (buttons & BUTTON_TRIANGLE) ? 128 : 0;
    analog[ANALOG_CIRCLE] = (buttons & BUTTON_CIRCLE) ? 128 : 0;
    analog[ANALOG_CROSS] = (buttons & BUTTON_CROSS) ? 128 : 0;
    analog[ANALOG_SQUARE] = (buttons & BUTTON_SQUARE) ? 128 : 0;
    analog[ANALOG_L1] = (buttons & BUTTON_L1) ? 128 : 0;
    analog[ANALOG_R1] = (buttons & BUTTON_R1) ? 128 : 0;
    analog[ANALOG_L2] = (buttons & BUTTON_L2) ? 128 : 0;
    analog[ANALOG_R2] = (buttons & BUTTON_R2) ? 128 : 0;
}

int Control::getActuatorCount()
{
    return source->actuatorCount;
}

/* Sets the requested vibration strength on the attached PSPort actuator slot. */
void Control::setMotor(int index, int strength)
{
    source->motors[index] = strength;
}

/* Clears all motor vibration levels on the attached PSPort. */
void Control::stopMotors()
{
    source->clearMotors();
}

int Control::getHeldButtons()
{
    return buttons;
}

int Control::getPressedButtons()
{
    return buttons & ~previousButtons;
}

int Control::getReleasedButtons()
{
    return ~buttons & previousButtons;
}

int Control::getAnalog(unsigned int index)
{
    return analog[index];
}

int Control::getState()
{
    return state;
}

int Control::getAnalogByte(unsigned int index)
{
    return analog[index];
}

int Control::getPreviousButtons()
{
    return previousButtons;
}

int Control::getButtons()
{
    return buttons;
}

int Control::getMode()
{
    return mode;
}

int Control::getType()
{
    return type;
}
