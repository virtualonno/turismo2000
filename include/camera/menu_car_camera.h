#ifndef MENU_CAR_CAMERA_H
#define MENU_CAR_CAMERA_H

#pragma interface

#include "simple_camera.h"

/* Circles the car in the menus: z is the distance from it, pitch the height. */
class MenuCarCamera : public SimpleCameraBase {
public:
    MenuCarCamera() { spin = 0.0f; }
    void setSpin(float spin) { this->spin = spin; }
    virtual void update(Control *control);
    virtual void applyView();

    float spin;                 /* degrees per frame */
};

#endif
