#ifndef CAMERA_MAN_H
#define CAMERA_MAN_H

#pragma interface

#include "menu_transitive.h"

namespace gt2k_menu {
/* Moves the camera that looks at the car. Its x is the distance between them. */
class CameraMan : public Transitive<1> {
public:
    CameraMan(Object *parent) : Transitive<1>(parent) {}
    void setCameraAngles();
    virtual void update();
};

}

#endif
