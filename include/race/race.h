#ifndef RACE_H
#define RACE_H

#include "game_object.h"
#include "race_course.h"
#include "race_entry.h"

/* The cars of a race. A derived class brings the array for them. */
class RaceEntryBase {
public:
    RaceEntryBase();
    virtual ~RaceEntryBase();
    virtual int accept(RaceEntryCar *car);
    virtual RaceEntryCar *create();
    void *operator new(__SIZE_TYPE__ size);
    void operator delete(void *p, __SIZE_TYPE__ size);
    void clear();
    int add(RaceEntryCar *car);         /* the index, or -1 if it is not accepted */
    void forEach(void *context, void (**callback)(void *, RaceEntryCar *));

    int getCount() const { return count; }
    RaceEntryCar *getEntry(unsigned int i) const { return cars[i]; }

    int count, capacity;
    RaceEntryCar **cars;
};

/* Who races where and for how long. */
class RaceContext {
public:
    RaceContext();
    ~RaceContext();
    void *operator new(__SIZE_TYPE__ size);
    void operator delete(void *p);
    void deleteEntries();
    void setEntries(RaceEntryBase *entries);
    void deleteCourse();
    void setCourse(RaceCourse *course);
    int resetClock();
    void tickClock();
    int isTimeUp();

    RaceEntryBase *entries;
    RaceCourse *course;
    int timeLimit, timeRemaining;       /* frames, a limit of 0 stands for none */
};

enum RaceMode { RACE_PLAYER, RACE_REPLAY, RACE_DEMO };
enum RaceResult { RACE_RUNNING, RACE_FINISHED, RACE_QUIT };

class RaceBase : public GameObject {
public:
    RaceBase();
    virtual ~RaceBase();
    void *operator new(__SIZE_TYPE__ size);
    void operator delete(void *p, __SIZE_TYPE__ size);
    virtual void start(int mode);
    virtual void finish(int result);    /* wakes the thread that made the race */
    void startSounds();
    void stopSounds();

    void setContext(RaceContext *value) { context = value; }
    RaceContext *getContext() const { return context; }
    void setSimulation(RaceSimulation *value) { simulation = value; }
    RaceSimulation *getSimulation() const { return simulation; }
    RaceCourse *getCourse() const { return context->course; }
    CourseScene *getCourseScene() const { return context->course->scene; }
    CameraSwitcher *getCameraSwitcher() { return &camera; }
    RaceCameraBase *getActiveCamera() const { return camera.activeCamera; }
    void setActiveCamera(RaceCameraBase *value) { camera.activeCamera = value; }
    void setPaused(int value) { paused = value; }
    int getPaused() const { return paused; }
    void setMode(int value) { mode = value; }
    int getMode() const { return mode; }
    int getResult() const { return result; }

    RaceContext *context;
    RaceSimulation *simulation;
    CameraSwitcher camera;
    int threadId;
    int mode;                   /* RaceMode */
    int paused;
    int result;                 /* RaceResult */
};

void addRaceHeapMemory(void *base, unsigned int size);
extern "C" RaceContext *createRaceContext(int);

#endif
