#ifndef RULER_UNIT_H
#define RULER_UNIT_H

#pragma interface

#include "side_ruler.h"

namespace gt2k_menu {
/* Image in a row of the ruler, that rolls with it. params[0] is its y in that row. */
class RulerUnit : public Image<1> {
public:
    RulerUnit(TexFile *texture, int image, SideRuler *ruler, int row, Object *parent) :
        Image<1>(texture, image, parent)
    {
        this->ruler = ruler;
        this->row = row;
        selected = 0;
    }
    void select() { selected = 1; }
    void deselect() { selected = 0; }
    virtual void draw();

    SideRuler *ruler;
    int row;
    int selected;               /* drawn half as large again */
};

}

#endif
