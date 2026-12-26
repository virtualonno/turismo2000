#ifndef PEAK_LIGHT_H
#define PEAK_LIGHT_H

#pragma interface

#include "menu_transitive.h"

namespace gt2k_menu {
/* Disc of light in the colour of the screen behind it. params[0] and params[1] are half the
   size of the part of the screen that it takes the colour from, in pixels; params[2] is how
   often it is drawn. */
class PeakLight : public Transitive<1> {
public:
    PeakLight(Object *parent) : Transitive<1>(parent)
    {
        shape = NO_SHAPE;
    }
    virtual void draw();
};

}

#endif
