#pragma implementation "menu_car_camera.h"

#include "menu_car_camera.h"
#include "pglu.h"

void MenuCarCamera::update(Control *control)
{
    yaw += spin;
    SimpleCameraBase::update(control);
}

void MenuCarCamera::applyView()
{
    float radius = z * pgluCosDegrees(pitch);
    float eyeX = radius * pgluSinDegrees(yaw);
    float eyeY = z * pgluSinDegrees(pitch);
    float eyeZ = radius * pgluCosDegrees(yaw);
    pgluLookAt(eyeX, eyeY, eyeZ, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
}
