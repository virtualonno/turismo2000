#include "camera.h"
#include "pglu.h"
#include "type_info.h"

RaceCameraBase::RaceCameraBase()
{
    eye.x = 0.0f;
    eye.y = 0.0f;
    eye.z = 0.0f;
    eye.w = 1.0f;
    previousEye = eye;
    car = 0;
    continuous = 0;
}

RaceCameraBase::~RaceCameraBase()
{
}

void RaceCameraBase::updateView(Control *control)
{
    continuous = 1;
    previousEye = eye;
    int result = updateMatrix(control);
    pglPushMatrix();
    pgluLoadMatrix(matrix.m);
    pgluInvertRigidMatrix();
    eye.x = 0.0f;
    eye.y = 0.0f;
    eye.z = 0.0f;
    eye.w = 1.0f;
    pgluTransformVector(&eye.x, &eye.x);
    pglPopMatrix();
    if (!result)
        previousEye = eye;
}

int RaceCameraBase::updateMatrix(Control *)
{
    return 1;
}

int RaceCameraBase::getViewKind()
{
    return VIEW_OUTSIDE;
}

int RaceCameraBase::getFlags()
{
    return 0;
}

void RaceCameraBase::setProjection(float left, float right, float bottom, float top,
                                   float nearPlane, float farPlane, float distance)
{
    pglScaledFrustum(left, right, bottom, top, nearPlane, farPlane, distance);
}

void RaceCameraBase::applyView()
{
    pgluMultMatrix(matrix.m);
}

RaceEntryCar *RaceCameraBase::getCar()
{
    return car;
}

float RaceCameraBase::getPreviousEyeZ()
{
    return previousEye.z;
}

float RaceCameraBase::getPreviousEyeY()
{
    return previousEye.y;
}

float RaceCameraBase::getPreviousEyeX()
{
    return previousEye.x;
}

float RaceCameraBase::getEyeZ()
{
    return eye.z;
}

float RaceCameraBase::getEyeY()
{
    return eye.y;
}

float RaceCameraBase::getEyeX()
{
    return eye.x;
}

int RaceCameraBase::getContinuous()
{
    return continuous;
}

void RaceCameraBase::setContinuous(int continuous)
{
    this->continuous = continuous;
}

RaceEntryCar *RaceCameraBase::getTarget()
{
    return car;
}

void RaceCameraBase::setTarget(RaceEntryCar *car)
{
    this->car = car;
}

extern const char g_raceCameraBaseTypeName[];

extern "C" int *getRaceCameraBaseTypeInfo()
{
    if (!__ti14RaceCameraBase[0]) {
        getCameraBaseTypeInfo();
        __rtti_si(__ti14RaceCameraBase, g_raceCameraBaseTypeName, (const std::type_info *)__ti10CameraBase);
    }
    return __ti14RaceCameraBase;
}
