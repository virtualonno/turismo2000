#ifndef CAR_MODEL_H
#define CAR_MODEL_H

/* The data units hold the virtual tables of these classes. */
#pragma interface

#include "material_callback.h"
#include "mesh.h"

/* One car of "car.dat", at three levels of detail. */
struct CarModelFile {
    struct Level {
        Mesh *mesh;
        TexFile *textures;
    };

    CarModelFile *base;         /* address the stored pointers are relative to */
    Level levels[3];
};

struct CarModel {
    /* The parts of a car mesh. Levels 0 and 1 have all three, level 2 the body. */
    enum Part { Body, Wheel, Shadow };
    enum BrakeLights { Dark, Lit };

    CarModelFile *file;
    int car, color;
    int reflectionAddress;      /* GS memory of the reflection image */
    float scale;
    BrakeLights brakeLights;
    int level;
    int unused28;               /* cleared, never read */
    int unused32[4];

    CarModel();
    ~CarModel();

    void select(int newCar);
    void clear();
    void drawBody();
    void drawBodyUnculled();
    void drawWheel();
    void drawShadow();
    int selectLevel();
};

/* Picks the texture of the car's colour and darkens the brake lights. */
struct CarModelMaterialCallback : MaterialCallback {
    int car, color;
    CarModel::BrakeLights brakeLights;

    CarModelMaterialCallback(CarModel *model);
    virtual void onMaterial(int id);
};

extern "C" {
void relocateCarModelFile(CarModelFile *file);
void loadCarModels(const char *name);
void freeCarModels();
}

#endif
