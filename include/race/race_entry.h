#ifndef RACE_ENTRY_H
#define RACE_ENTRY_H

#include "camera.h"
#include "car_model.h"
#include "entry_sound.h"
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

#endif
