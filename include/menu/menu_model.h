#ifndef MENU_MODEL_H
#define MENU_MODEL_H

#pragma interface

#include "menu_transitive.h"

namespace gt2k_menu {
/* Draws the car. params[0] and params[1] blur the picture sideways and upwards, params[2]
   above 0 shows the reflection in the floor. */
class Model : public Transitive<1> {
public:
    Model(int number, Object *parent) : Transitive<1>(parent)
    {
        this->number = number;
    }
    virtual void update();
    virtual void draw();

    int number;                 /* always 0, nothing reads it */
};

}

#endif
