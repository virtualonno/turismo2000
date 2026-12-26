#ifndef RACE_FESTIVAL_H
#define RACE_FESTIVAL_H

#pragma interface

#include "particle_field.h"
#include "pglu.h"
#include "race.h"
#include "race_display.h"
#include "race_input.h"
#include "race_pause.h"

/* The race of the PlayStation Festival: six cars at Seattle against the clock. */

class RacePS2FestivalEntry : public RaceEntryBase {
public:
    RacePS2FestivalEntry();
    virtual ~RacePS2FestivalEntry();
    void *operator new(__SIZE_TYPE__ size);
    void operator delete(void *p, __SIZE_TYPE__ size);

    RaceEntryCar *storage[RACE_CARS];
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

    RaceInput input;
    RaceDisplay display;
    RacePause pause;
    int textureAddress;                 /* GS memory of the course textures, or -1 */
    ParticleField *particles;
    PgluFlare flare;                    /* of the sun */
    int finished;
};

/* Looks at the surroundings that a car reflects. */
class DynamicEnvmapCamera : public CameraBase {
public:
    DynamicEnvmapCamera();
    void place(CameraSwitcher *view);
    virtual void applyView();

    float matrix[16] __attribute__((aligned(16)));
    float angle, height;
};

#endif
