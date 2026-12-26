#ifndef MENU_SHOWROOM_H
#define MENU_SHOWROOM_H

#ifdef __cplusplus
#include "camera.h"
#include "car_model.h"
#include "car_physics.h"

/* The car that turns behind the menus. It is drawn twice, once as its mirror image in the
   floor. */
class MenuShowroom {
public:
    CarPhysics physics;         /* says where the wheels are */
    CarModel model;
    int color;
    int brakeLights;
    int antialias;
    unsigned short *reflectionImage; /* the surroundings that the car reflects */
    MenuCarCamera camera;

    /* Set by the menu object that draws the car: */
    int blended;                /* drawn apart and then laid over the screen in the colour below */
    float blendColor[4];
    float blurX, blurY;
    int blurSamples;
    int mirrored;

    MenuShowroom() :
        color(0), brakeLights(0), antialias(0), reflectionImage(0), blended(0)
    {
        blendColor[0] = 0.5f;
        blendColor[1] = 0.5f;
        blendColor[2] = 0.5f;
        blendColor[3] = 0.5f;
        blurX = 0.0f;
        blurY = 0.0f;
        blurSamples = 1;
        mirrored = 0;
    }

    void initialize();
    void loadReflectionImage(const char *path);
    void freeReflectionImage();
    MenuCarCamera *getCamera() { return &camera; }
    void updateCamera();
    void applyLights();
    void drawCar();
    void draw();

    void setBlendColor(float red, float green, float blue, float alpha)
    {
        blended = 1;
        blendColor[0] = red;
        blendColor[1] = green;
        blendColor[2] = blue;
        blendColor[3] = alpha;
    }

    void setBlur(float x, float y)
    {
        blended = 1;
        blurSamples = 8;
        blurX = x;
        blurY = y;
    }
};

extern "C" {
extern MenuShowroom g_menuShowroom;
}
#else
struct MenuShowroom {
    unsigned int words[326];
};

extern struct MenuShowroom g_menuShowroom;
#endif

#endif
