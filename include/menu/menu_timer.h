#ifndef MENU_TIMER_H
#define MENU_TIMER_H

#pragma interface

#include "gt2k_menu.h"

namespace gt2k_menu {
/* Calls a function after a while and finishes. */
class Timer : public Object {
public:
    typedef void (*Callback)(Object *);

    Timer(Object *parent, Callback callback, float seconds) : Object(parent)
    {
        this->callback = callback;
        frames = (int)(seconds * 60.0f);
    }
    virtual void update();

    Callback callback;
    int frames;
};

}

#endif
