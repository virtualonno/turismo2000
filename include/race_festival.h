#ifndef RACE_FESTIVAL_H
#define RACE_FESTIVAL_H

/* The data units hold the virtual tables of these classes. */
#pragma interface

#include "particle_field.h"
#include "pglu.h"
#include "race.h"
#include "race_input.h"

/* The race of the PlayStation Festival: six cars at Seattle against the clock. */

class RacePS2FestivalEntry : public RaceEntryBase {
public:
    RacePS2FestivalEntry();
    virtual ~RacePS2FestivalEntry();
    void *operator new(__SIZE_TYPE__ size);
    void operator delete(void *p, __SIZE_TYPE__ size);

    RaceEntryCar *storage[RACE_CARS];
};

/* What is drawn over the race while the player drives. */
class RaceDisplay {
public:
    virtual ~RaceDisplay();
    void draw(BackgroundSurface *surface, RaceContext *race, RaceCameraBase *camera);
};

class RacePause {
public:
    enum { CONTINUE = 1, QUIT };

    RacePause();
    virtual ~RacePause();
    void reset();
    int update(Control *control);       /* the line that was chosen, or 0 */
    void draw(BackgroundSurface *surface, RaceContext *race, RaceCameraBase *camera);
    int getSelection();

    short selection;
};

class RacePS2Festival : public RaceBase {
public:
    RacePS2Festival();
    virtual ~RacePS2Festival();
    void *operator new(__SIZE_TYPE__ size);
    void operator delete(void *p, __SIZE_TYPE__ size);
    virtual void update();
    virtual void draw(BackgroundSurface *surface);
    virtual void start(int mode);
    virtual void finish(int result);
    void freeCourseTextures();
    RaceInput *getInput() { return &input; }
    PgluFlare *getFlare() { return &flare; }

    RaceInput input;
    RaceDisplay display;
    RacePause pause;
    int textureAddress;                 /* GS memory of the course textures, or -1 */
    ParticleField *particles;
    PgluFlare flare;                    /* of the sun */
    int finished;
};

/* race_hud.cpp */
extern "C" void drawRaceHud(const RaceVehicle *vehicle, int frames);

#endif
