#include "camera.h"
#include "pglu.h"
#include "type_info.h"

CourseCamera::CourseCamera()
{
    zoom = 1.0f;
    pendingMatrix.m[0] = 1.0f;
    pendingMatrix.m[4] = 0.0f;
    pendingMatrix.m[8] = 0.0f;
    pendingMatrix.m[12] = 0.0f;
    pendingMatrix.m[1] = 0.0f;
    pendingMatrix.m[5] = 1.0f;
    pendingMatrix.m[9] = 0.0f;
    pendingMatrix.m[13] = 0.0f;
    pendingMatrix.m[2] = 0.0f;
    pendingMatrix.m[6] = 0.0f;
    pendingMatrix.m[10] = 1.0f;
    pendingMatrix.m[14] = 0.0f;
    pendingMatrix.m[3] = 0.0f;
    pendingMatrix.m[7] = 0.0f;
    pendingMatrix.m[11] = 0.0f;
    pendingMatrix.m[15] = 1.0f;
    shot = -1;
    pendingShot = -1;
    viewKind = VIEW_OUTSIDE;
    flags = 0;
}

CourseCamera::~CourseCamera()
{
}

int CourseCamera::updateMatrix(Control *)
{
    matrix = pendingMatrix;
    shot = pendingShot;
    return 1;
}

int CourseCamera::getViewKind()
{
    return viewKind;
}

int CourseCamera::getFlags()
{
    return flags;
}

void CourseCamera::setProjection(float left, float right, float bottom, float top,
                                 float nearPlane, float farPlane, float distance)
{
    pglScaledFrustum(left, right, bottom, top, nearPlane, farPlane, distance * zoom);
}

void CourseCamera::setFlags(int flags)
{
    this->flags = flags;
}

void CourseCamera::setViewKind(int kind)
{
    viewKind = kind;
}

void CourseCamera::setShot(int shot)
{
    this->shot = shot;
}

void CourseCamera::storeMatrix()
{
    pgluStoreMatrix(pendingMatrix.m);
}

void CourseCamera::setZoom(float zoom)
{
    this->zoom = zoom;
}

extern const char g_courseCameraTypeName[];

extern "C" int *getCourseCameraTypeInfo()
{
    if (!__ti12CourseCamera[0]) {
        getRaceCameraBaseTypeInfo();
        __rtti_si(__ti12CourseCamera, g_courseCameraTypeName, (const std::type_info *)__ti14RaceCameraBase);
    }
    return __ti12CourseCamera;
}
