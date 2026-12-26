#ifndef RACE_H
#define RACE_H

#include "camera.h"
#include "car_model.h"
#include "entry_sound.h"
#include "game_object.h"
#include "race_simulation.h"

/* What the race shows of one car. */
class RaceEntryCar {
public:
    RaceEntryCar();
    virtual ~RaceEntryCar();
    void *operator new(__SIZE_TYPE__ size);
    void operator delete(void *p);
    void release();
    void bindCamera();
    void draw();
    void updateSound(CameraSwitcher *view, int mode);

    void setIndex(int value) { index = value; }
    int getIndex() const { return index; }
    void setColor(int value) { color = value; }
    int getColor() const { return color; }
    void setTransmission(int value) { transmission = value; }
    int getTransmission() const { return transmission; }
    void setVariant(int value) { variant = value; }
    int getVariant() const { return variant; }
    void setVibration(int value) { vibration = value; }
    int getVibration() const { return vibration; }
    void setVehicle(RaceVehicle *value) { vehicle = value; }
    RaceVehicle *getVehicle() const { return vehicle; }
    AutomobileCamera *getCamera() { return &camera; }
    CarModel *getModel() { return &model; }
    EntrySound *getSound() { return &sound; }
    void startSound() { sound.start(); }
    void stopSound() { sound.stop(); }
    void setInput(RaceInput *value) { input = value; }
    RaceInput *getInput() const { return input; }

    int index;
    RaceVehicle *vehicle;
    AutomobileCamera camera __attribute__((aligned(64)));
    CarModel model;
    EntrySound sound;
    RaceInput *input;           /* 0 if the computer drives */
    int color;
    int transmission;           /* ShiftMode */
    int variant;                /* 1 for the racing version of the car */
    int vibration;
};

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
