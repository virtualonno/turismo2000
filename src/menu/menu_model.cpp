/* Menu drawable driving g_menuShowroom color, blur (params[0..1]), and mirror reflection (params[2]). */
#pragma implementation "menu_model.h"

#include "menu_showroom.h"
#include "menu_model.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

void Model::update()
{
    Transitive<1>::update();
    g_menuShowroom.updateCamera();
}

void Model::draw()
{
    g_menuShowroom.setBlendColor(colors[0].red, colors[0].green, colors[0].blue, colors[0].alpha);
    if (params[0] > 0.0f || params[1] > 0.0f)
        g_menuShowroom.setBlur(params[0], params[1]);
    else
        g_menuShowroom.blurSamples = 1;
    if (params[2] > 0.0f)
        g_menuShowroom.mirrored = 1;
    else
        g_menuShowroom.mirrored = 0;
    g_menuShowroom.draw();
}
