#include "control.h"
#include "type_info.h"

Control::~Control()
{
}

/* Controllers without pressure report half of it for every pressed button. */
void Control::update()
{
    if (mode == CONTROL_PRESSURE)
        return;

    setAnalog(ANALOG_LEFT, (buttons & BUTTON_LEFT) ? 128 : 0);
    setAnalog(ANALOG_RIGHT, (buttons & BUTTON_RIGHT) ? 128 : 0);
    setAnalog(ANALOG_UP, (buttons & BUTTON_UP) ? 128 : 0);
    setAnalog(ANALOG_DOWN, (buttons & BUTTON_DOWN) ? 128 : 0);
    setAnalog(ANALOG_TRIANGLE, (buttons & BUTTON_TRIANGLE) ? 128 : 0);
    setAnalog(ANALOG_CIRCLE, (buttons & BUTTON_CIRCLE) ? 128 : 0);
    setAnalog(ANALOG_CROSS, (buttons & BUTTON_CROSS) ? 128 : 0);
    setAnalog(ANALOG_SQUARE, (buttons & BUTTON_SQUARE) ? 128 : 0);
    setAnalog(ANALOG_L1, (buttons & BUTTON_L1) ? 128 : 0);
    setAnalog(ANALOG_R1, (buttons & BUTTON_R1) ? 128 : 0);
    setAnalog(ANALOG_L2, (buttons & BUTTON_L2) ? 128 : 0);
    setAnalog(ANALOG_R2, (buttons & BUTTON_R2) ? 128 : 0);
}

int Control::getActuatorCount()
{
    return source->actuatorCount;
}

void Control::setMotor(int index, int strength)
{
    source->motors[index] = strength;
}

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

extern "C" int *getControlTypeInfo()
{
    if (!__ti7Control[0])
        __rtti_user(__ti7Control, "7Control");
    return __ti7Control;
}
