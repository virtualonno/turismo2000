#ifndef BLUR_2D_H
#define BLUR_2D_H

#pragma interface

#include "menu_transitive.h"

namespace gt2k_menu {
/* Blurs what has been drawn so far. The width and height say how far. */
class Blur2D : public Transitive<1> {
public:
    Blur2D(Object *parent) : Transitive<1>(parent)
    {
        shape = SHAPE_EMPTY;
    }
    virtual void draw();
};

}

#endif
