#include "car_state.h"
#include "control.h"
#include "pglu.h"
#include "race.h"
#include "type_info.h"

/* Where the camera sits on the car. */
struct AutomobileCameraView {
    float x, y, z;
    int stabilize;              /* stays level and turns later than the car */
};

extern const AutomobileCameraView g_automobileCameraViews[AutomobileCamera::VIEW_COUNT];

AutomobileCamera::AutomobileCamera()
{
    view = VIEW_BEHIND_CAR;
    lookBack = 0;
}

AutomobileCamera::~AutomobileCamera()
{
}

void AutomobileCamera::applyTransform()
{
    const AutomobileCameraView *view = &g_automobileCameraViews[this->view];
    RaceVehicle *vehicle = car->vehicle;
    pgluTranslate(view->x, view->y, view->z);

    const float turn = 6.283185307f;
    const float unit = 1.0f / 4096.0f;
    float yaw = vehicle->state.yaw * turn * unit;
    float pitch = vehicle->state.pitch * turn * unit;
    float roll = vehicle->state.roll * turn * unit;
    if (view->stabilize) {
        yaw -= vehicle->state.cameraYaw * turn * unit;
        pitch -= vehicle->state.cameraPitch * turn * unit;
        roll = 0.0f;
    }
    if (lookBack)
        yaw += 3.141592654f;

    const float degrees = 57.29578f;
    pgluRotateZ(roll * degrees);
    pgluRotateX(-pitch * degrees);
    pgluRotateY(-yaw * degrees);
    pgluTranslate(-vehicle->position[0], -vehicle->position[1], -vehicle->position[2]);
}

int AutomobileCamera::updateMatrix(Control *control)
{
    if (control->getPressedButtons() & BUTTON_R1) {
        if (++view >= VIEW_COUNT)
            view = 0;
        continuous = 0;
    }
    int previous = lookBack;
    lookBack = 0;
    if (control->getHeldButtons() & BUTTON_L1)
        lookBack = 1;
    if (previous != lookBack)
        continuous = 0;

    pglPushMatrix();
    pgluLoadIdentity();
    applyTransform();
    pgluStoreMatrix(matrix.m);
    pglPopMatrix();
    return 1;
}

int AutomobileCamera::getViewKind()
{
    return view != 0 ? VIEW_BEHIND_CAR : VIEW_FROM_CAR;
}

void AutomobileCamera::setProjection(float left, float right, float bottom, float top,
                                     float nearPlane, float farPlane, float distance)
{
    pglScaledFrustum(left, right, bottom, top, nearPlane, farPlane, distance * 1.428148f);
}

extern const char g_automobileCameraTypeName[];

extern "C" int *getAutomobileCameraTypeInfo()
{
    if (!__ti16AutomobileCamera[0]) {
        getRaceCameraBaseTypeInfo();
        __rtti_si(__ti16AutomobileCamera, g_automobileCameraTypeName, (const std::type_info *)__ti14RaceCameraBase);
    }
    return __ti16AutomobileCamera;
}
