/* Menu script node that resets showroom camera angles and drives camera Z from Drawable::x. */
#pragma implementation "camera_man.h"

#include "menu_showroom.h"
#include "camera_man.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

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
