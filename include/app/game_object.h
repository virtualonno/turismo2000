#ifndef GAME_OBJECT_H
#define GAME_OBJECT_H

/* The data units hold the virtual tables of these classes. */
#pragma interface

#include "background_surface.h"
#include "ee_kernel_calls.h"

struct TexFile;

/* What fills the screen: an opening image, the menu or the race. The frame thread updates
   and draws one of them for each frame. */
class GameObject {
public:
    virtual ~GameObject();
    virtual void update();
    virtual void draw(BackgroundSurface *surface);
};

/* What the player chooses in the menu. */
struct MenuSettings {
    int color;
    int variant;                /* 1 for the racing version of the car */
    int transmission;           /* ShiftMode */
    int vibration;
};

extern "C" {
void runFrameThread(void);
int startFrameThread(void);
void setFrameObject(GameObject *object);    /* from the next frame on */
GameObject *getFrameObject(void);
void playAttractMovie(void);
void playOpeningImages(void);
int runTopMenu(MenuSettings *settings);     /* 1 for the demonstration */
}

void stopFrameThread(void);
void pauseFrameThread(void);
void resumeFrameThread(void);

extern GameObject *g_nextFrameObject, *g_frameObject;
extern int g_frameThreadId, g_frameStopThreadId, g_framePauseThreadId;

#endif
