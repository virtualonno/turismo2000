#ifndef RACE_DISPLAY_H
#define RACE_DISPLAY_H

#include "background_surface.h"
#include "control.h"

class RaceCameraBase;
class RaceContext;
struct RaceVehicle;

/* What is drawn over the race while the player drives. */
class RaceDisplay {
public:
    virtual ~RaceDisplay();
    virtual void draw(BackgroundSurface *surface, RaceContext *race, RaceCameraBase *camera);
};

/* race_hud.cpp */
extern "C" void drawRaceHud(const RaceVehicle *vehicle, int frames);

#endif
