#pragma implementation "simple_camera.h"

#include "simple_camera.h"
#include "pgl.h"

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
