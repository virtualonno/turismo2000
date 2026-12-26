#ifndef TOP_MENU_H
#define TOP_MENU_H

#pragma interface

#include "game_object.h"
#include "gt2k_menu.h"

namespace gt2k_menu {
/* The screen of the menu; the objects in it do the work. */
class TopMenu : public GameObject {
public:
    TopMenu() { g_menuObjectRoot.reset(); }
    virtual void update();
    virtual void draw(BackgroundSurface *surface);
};

}

#endif
