/* Base RaceBase frame-object lifecycle, race startup, sound control, and thread completion. */
#include "ee_kernel_calls.h"
#include "race.h"

RaceBase::RaceBase()
{
    context = 0;
    simulation = 0;
    threadId = GetThreadId();
    mode = RACE_PLAYER;
    paused = 0;
    result = RACE_RUNNING;
}

RaceBase::~RaceBase()
{
}

/* Loads the course, binds entry vehicles/cameras/models, initializes simulation, and starts sounds. */
void RaceBase::start(int mode)
{
    RaceContext *race = context;
    paused = 0;
    RaceCourse *course = race->course;
    this->mode = mode;
    course->load();
    int count = race->entries->count;
    for (int i = 0; i < count; ++i) {
        RaceEntryCar *car = race->entries->cars[i];
        car->vehicle = &simulation->vehicles[i];
        car->bindCamera();
        car->model.select(i);
    }
    initializeRaceSimulation(simulation, race);
    context->course->texturePool.reset();
    startSounds();
}

/* Records the race result, detaches the active frame object, and wakes the owning thread. */
void RaceBase::finish(int result)
{
    this->result = result;
    setFrameObject(0);
    WakeupThread(threadId);
}

/* Starts engine and tire audio channels for every car entry in the race. */
void RaceBase::startSounds()
{
    RaceContext *race = context;
    for (int i = 0; i < race->entries->getCount(); ++i)
        race->entries->getEntry(i)->startSound();
}

/* Stops engine and tire audio channels for every car entry in the race. */
void RaceBase::stopSounds()
{
    RaceContext *race = context;
    for (int i = 0; i < race->entries->getCount(); ++i)
        race->entries->getEntry(i)->stopSound();
}
