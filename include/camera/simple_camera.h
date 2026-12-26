#ifndef SIMPLE_CAMERA_H
#define SIMPLE_CAMERA_H

#pragma interface

#include "c_library.h"
#include "camera.h"
#include "control.h"

/* A camera with a frustum, a position and angles in degrees. */
class SimpleCameraBase : public CameraBase {
public:
    void setPosition(float x, float y, float z)
    {
        this->x = x;
        this->y = y;
        this->z = z;
    }
    void setAngles(float pitch, float yaw, float roll)
    {
        this->pitch = pitch;
        this->yaw = yaw;
        this->roll = roll;
    }
    void setOffset(float x, float y)
    {
        offsetX = x;
        offsetY = y;
    }
    void setFrustum(float left, float right, float bottom, float top,
                    float nearPlane, float farPlane)
    {
        setFrustum(left, right, bottom, top, nearPlane, farPlane, nearPlane);
    }
    void setNearPlane(float nearPlane) { this->nearPlane = nearPlane; }
    void setFarPlane(float farPlane) { this->farPlane = farPlane; }
    float getNearPlane() { return nearPlane; }
    float getFarPlane() { return farPlane; }
    void print()
    {
        printf("(%f, %f, %f) %f %f %f\n", x, y, z, pitch, yaw, roll);
    }
    virtual void update(Control *control);          /* keeps the angles within half a turn */
    virtual void applyProjection();
    void setFrustum(float left, float right, float bottom, float top,
                    float nearPlane, float farPlane, float distance);

    float offsetX, offsetY;
    float x, y, z;
    float pitch, yaw, roll;
    float left, right, bottom, top, nearPlane, farPlane, distance;
};

#endif
