#include "camera.h"
#include "pglu.h"
#include "type_info.h"
#define __EMBEDDED_CXX__
#include <new>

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

/* The compiler's copies of the inline members. */

extern "C" void setMenuCarCameraSpin(MenuCarCamera *camera, float spin)
    __asm__("setSpin__13MenuCarCameraf");
extern "C" MenuCarCamera *constructMenuCarCamera(MenuCarCamera *camera) __asm__("__13MenuCarCamera");

extern "C" void setMenuCarCameraSpin(MenuCarCamera *camera, float spin)
{
    camera->setSpin(spin);
}

extern "C" MenuCarCamera *constructMenuCarCamera(MenuCarCamera *camera)
{
    return new (camera) MenuCarCamera;
}

extern const char g_menuCarCameraTypeName[];

extern "C" int *getMenuCarCameraTypeInfo()
{
    if (!__ti13MenuCarCamera[0]) {
        getSimpleCameraBaseTypeInfo();
        __rtti_si(__ti13MenuCarCamera, g_menuCarCameraTypeName, (const std::type_info *)__ti16SimpleCameraBase);
    }
    return __ti13MenuCarCamera;
}

/* The compiler's own destructor, down to the class that has one. */
extern "C" void destroyMenuCarCamera(MenuCarCamera *camera, int flags) __asm__("_$_13MenuCarCamera");
extern "C" void destroyMenuCarCamera(MenuCarCamera *camera, int flags)
{
    destroyCameraBase(camera, flags);
}
