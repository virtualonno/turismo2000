#include "c_library.h"
#include "camera.h"
#include "pgl.h"
#include "type_info.h"

void SimpleCameraBase::setFrustum(float left, float right, float bottom, float top,
                                  float nearPlane, float farPlane, float distance)
{
    this->left = left;
    this->right = right;
    this->bottom = bottom;
    this->top = top;
    this->nearPlane = nearPlane;
    this->farPlane = farPlane;
    this->distance = distance;
}

void SimpleCameraBase::applyProjection()
{
    pglScaledFrustum(left, right, bottom, top, nearPlane, farPlane, distance);
}

void SimpleCameraBase::update(Control *)
{
    while (pitch > 180.0f)
        pitch -= 360.0f;
    while (pitch < -180.0f)
        pitch += 360.0f;
    while (yaw > 180.0f)
        yaw -= 360.0f;
    while (yaw < -180.0f)
        yaw += 360.0f;
    while (roll > 180.0f)
        roll -= 360.0f;
    while (roll < -180.0f)
        roll += 360.0f;
}

void SimpleCameraBase::print()
{
    printf("(%f, %f, %f) %f %f %f\n", x, y, z, pitch, yaw, roll);
}

/* The compiler's copies of the inline members. */

extern "C" float getSimpleCameraFarPlane(SimpleCameraBase *camera)
    __asm__("getFarPlane__16SimpleCameraBase");
extern "C" float getSimpleCameraNearPlane(SimpleCameraBase *camera)
    __asm__("getNearPlane__16SimpleCameraBase");
extern "C" void setSimpleCameraFarPlane(SimpleCameraBase *camera, float farPlane)
    __asm__("setFarPlane__16SimpleCameraBasef");
extern "C" void setSimpleCameraNearPlane(SimpleCameraBase *camera, float nearPlane)
    __asm__("setNearPlane__16SimpleCameraBasef");
extern "C" void setSimpleCameraFrustum(SimpleCameraBase *camera, float left, float right,
                                       float bottom, float top, float nearPlane, float farPlane)
    __asm__("setFrustum__16SimpleCameraBaseffffff");
extern "C" void setSimpleCameraOffset(SimpleCameraBase *camera, float x, float y)
    __asm__("setOffset__16SimpleCameraBaseff");
extern "C" void setSimpleCameraAngles(SimpleCameraBase *camera, float pitch, float yaw, float roll)
    __asm__("setAngles__16SimpleCameraBasefff");
extern "C" void setSimpleCameraPosition(SimpleCameraBase *camera, float x, float y, float z)
    __asm__("setPosition__16SimpleCameraBasefff");

extern "C" float getSimpleCameraFarPlane(SimpleCameraBase *camera)
{
    return camera->getFarPlane();
}

extern "C" float getSimpleCameraNearPlane(SimpleCameraBase *camera)
{
    return camera->getNearPlane();
}

extern "C" void setSimpleCameraFarPlane(SimpleCameraBase *camera, float farPlane)
{
    camera->setFarPlane(farPlane);
}

extern "C" void setSimpleCameraNearPlane(SimpleCameraBase *camera, float nearPlane)
{
    camera->setNearPlane(nearPlane);
}

extern "C" void setSimpleCameraFrustum(SimpleCameraBase *camera, float left, float right,
                                       float bottom, float top, float nearPlane, float farPlane)
{
    camera->setFrustum(left, right, bottom, top, nearPlane, farPlane);
}

extern "C" void setSimpleCameraOffset(SimpleCameraBase *camera, float x, float y)
{
    camera->setOffset(x, y);
}

extern "C" void setSimpleCameraAngles(SimpleCameraBase *camera, float pitch, float yaw, float roll)
{
    camera->setAngles(pitch, yaw, roll);
}

extern "C" void setSimpleCameraPosition(SimpleCameraBase *camera, float x, float y, float z)
{
    camera->setPosition(x, y, z);
}

extern const char g_simpleCameraBaseTypeName[];

extern "C" int *getSimpleCameraBaseTypeInfo()
{
    if (!__ti16SimpleCameraBase[0]) {
        getCameraBaseTypeInfo();
        __rtti_si(__ti16SimpleCameraBase, g_simpleCameraBaseTypeName, (const std::type_info *)__ti10CameraBase);
    }
    return __ti16SimpleCameraBase;
}

/* The compiler's own destructor: it only has the base class to destroy. */
extern "C" void destroySimpleCameraBase(SimpleCameraBase *camera, int flags) __asm__("_$_16SimpleCameraBase");
extern "C" void destroySimpleCameraBase(SimpleCameraBase *camera, int flags)
{
    destroyCameraBase(camera, flags);
}
