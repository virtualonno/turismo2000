#ifndef RACE_PAUSE_H
#define RACE_PAUSE_H

#include "background_surface.h"
#include "camera.h"
#include "control.h"
#include "race.h"

class RacePause {
public:
    enum { CONTINUE = 1, QUIT };

    RacePause();
    virtual ~RacePause();
    void reset();
    virtual int update(Control *control);       /* the line that was chosen, or 0 */
    virtual void draw(BackgroundSurface *surface, RaceContext *race, RaceCameraBase *camera);
    int getSelection();

    short selection;
};

#endif
