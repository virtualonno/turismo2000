#include "menu_showroom.h"
#include "menu_type_info.h"
#include "menu_widgets.h"

using namespace gt2k_menu;

void CameraMan::setCameraAngles()
{
    g_menuShowroom.getCamera()->setAngles(5.0f, 190.0f, 0.0f);
}

void CameraMan::update()
{
    Transitive<1>::update();
    MenuCarCamera *camera = g_menuShowroom.getCamera();
    camera->z = x;
    camera->y = camera->x = 0.0f;
}

CameraMan::CameraMan(Object *parent) : Transitive<1>(parent)
{
}

/* The functions that the compiler writes for the class. */

extern const char g_menuCameraManTypeName[];
extern const char g_cameraManTransitive1TypeName[];

extern "C" int *getMenuCameraManTypeInfo()
{
    if (!__tiQ29gt2k_menu9CameraMan[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menu9CameraMan, g_menuCameraManTypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menu9CameraMan;
}

extern "C" void destroyMenuCameraMan(CameraMan *cameraMan, int flags)
    __asm__("_$_Q29gt2k_menu9CameraMan");
extern "C" void destroyMenuCameraMan(CameraMan *cameraMan, int flags)
{
    cameraMan->CameraMan::~CameraMan();
    if (flags & 1)
        Object::operator delete(cameraMan);
}

extern "C" int *getCameraManTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_cameraManTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void updateCameraManTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

extern "C" void destroyCameraManTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
