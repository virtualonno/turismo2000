#ifndef OPENING_IMAGE_H
#define OPENING_IMAGE_H

#pragma interface

#include "game_object.h"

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

#endif
