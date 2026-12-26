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

/* A picture that fades in and out again and then hands over to the next one. */
class OpeningImage : public GameObject {
public:
    OpeningImage(TexFile *image, int index)
    {
        threadId = -1;
        next = 0;
        handover = HANDOVER_DONE;
        this->image = image;
        this->index = index;
    }
    ~OpeningImage() {}
    void setTime(int elapsed, int remaining)
    {
        this->elapsed = elapsed;
        this->remaining = remaining;
    }
    void waitForEnd() { threadId = GetThreadId(); }
    int chain(OpeningImage *next)
    {
        this->next = next;
        handover = HANDOVER_PENDING;
        return 1;
    }
    virtual void update();
    virtual void draw(BackgroundSurface *surface);

    TexFile *image;
    int index;                  /* of the texture */
    float intensity;
    int elapsed, remaining;     /* frames */
    int threadId;               /* to wake at the end, or -1 */
    OpeningImage *next;
    enum { HANDOVER_DONE, HANDOVER_PENDING } handover;    /* to the next one */
};

/* What the player chooses in the menu. */
struct MenuSettings {
    int color;
    int variant;                /* 1 for the racing version of the car */
    int transmission;           /* ShiftMode */
    int vibration;
};

extern "C" {
void runFrameThread();
int startFrameThread();
void setFrameObject(GameObject *object);    /* from the next frame on */
GameObject *getFrameObject();
void playOpeningImages();
int runTopMenu(MenuSettings *settings);     /* 1 for the demonstration */
}

/* The destructor under a name, for the units that write out one of a derived class. */
extern "C" void destroyGameObject(GameObject *object, int flags) __asm__("_$_10GameObject");

void stopFrameThread(void);
void pauseFrameThread(void);
void resumeFrameThread(void);

extern GameObject *g_nextFrameObject, *g_frameObject;

#endif
