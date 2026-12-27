#pragma implementation "simple_camera.h"

/* Simple camera frustum state and angle normalization. */
#include "simple_camera.h"
#include "pgl.h"

/* Stores the frustum bounds, clipping planes, and projection distance. */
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

/* Applies the stored frustum through the PGL projection helper. */
void SimpleCameraBase::applyProjection()
{
    pglScaledFrustum(left, right, bottom, top, nearPlane, farPlane, distance);
}

/* Normalizes pitch, yaw, and roll into the inclusive half-turn range. */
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
