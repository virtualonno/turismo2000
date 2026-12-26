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

void RaceBase::start(int newMode)
{
    RaceContext *race = context;
    paused = 0;
    RaceCourse *course = race->course;
    mode = newMode;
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

void RaceBase::finish(int newResult)
{
    result = newResult;
    setFrameObject(0);
    WakeupThread(threadId);
}

void RaceBase::startSounds()
{
    RaceContext *race = context;
    for (int i = 0; i < race->entries->getCount(); ++i)
        race->entries->getEntry(i)->startSound();
}

void RaceBase::stopSounds()
{
    RaceContext *race = context;
    for (int i = 0; i < race->entries->getCount(); ++i)
        race->entries->getEntry(i)->stopSound();
}
