#include "literals.h"
#include "pglu.h"
#include "app_display.h"
#include "c_library.h"
#include "car_model.h"
#include "ee_scalar.h"
#include "type_info.h"
#include "volume.h"
#include <eekernel.h>

struct CarModelArchive {
    unsigned int base;
    CarModelFile *cars[6];
};

extern CarModelArchive *g_carModels;
extern int g_carColorCounts[], g_carDefaultColors[];
extern float g_blackEmission[];

extern "C" void relocateCarModelFile(CarModelFile *file)
{
    int offset = (int)file - (int)file->base;
    file->base = file;
    for (int i = 0; i < 3; ++i) {
        if (file->levels[i].mesh) {
            RELOCATE(file->levels[i].mesh, offset);
            relocateMesh(file->levels[i].mesh);
        }
        if (file->levels[i].textures) {
            RELOCATE(file->levels[i].textures, offset);
            pgluMapTexFile(file->levels[i].textures);
        }
    }
}

extern "C" void loadCarModels(const char *name)
{
    g_carModels = (CarModelArchive *)loadVolumeFile(name, 0, 0);
    int offset = (unsigned int)g_carModels - g_carModels->base;
    for (int i = 0; i < 6; ++i) {
        RELOCATE(g_carModels->cars[i], offset);
        relocateCarModelFile(g_carModels->cars[i]);
    }
}

extern "C" void freeCarModels()
{
    free(g_carModels);
    g_carModels = 0;
}

void CarModel::select(int newCar)
{
    scale = 1.0f;
    brakeLights = Dark;
    level = 0;
    unused28 = 0;
    car = newCar;
    file = g_carModels->cars[car];
    reflectionAddress = 0;
}

void CarModel::clear()
{
    file = 0;
}

CarModelMaterialCallback::CarModelMaterialCallback(CarModel *model)
{
    initialize();
    int level = model->level;
    imageAddress = model->reflectionAddress;
    textures = &model->file->levels[level].textures;
    materials = model->file->levels[level].mesh->materials;
    car = model->car;
    color = model->color;
    brakeLights = model->brakeLights;
}

void CarModelMaterialCallback::onMaterial(int id)
{
    int newTexture = getMaterialIdTexture(id);
    int newMaterial = getMaterialIdMaterial(id);
    if (newTexture && newTexture != texture) {
        if (newTexture == ReflectionTexture) {
            pgluResetTextureState();
            pglTexImage(0, imageAddress, PGL_PSMCT16, 256);
            pglTexSize(256, 256);
            pglBlendFunc(PGL_BLEND_ADD_FIXED, 1.0f);
        } else {
            if (bank != g_materialTextureBank) {
                g_appDisplay.transientTextures.upload(textures[g_materialTextureBank]);
                bank = g_materialTextureBank;
            }
            int count = g_carColorCounts[car];
            int variant = (color + g_carDefaultColors[car]) % count;
            int index = (newTexture - 1) * count + variant;
            pgluSetTextureRegisters(&textures[bank]->textures[index]);
        }
        texture = newTexture;
    }
    if (newMaterial && newMaterial != material) {
        if (materials) {
            PgluMaterial *m = materials + newMaterial;
            pgluSetMaterial(m - 1);
            if (!brakeLights)
                pglMaterialfv(PGL_FRONT, PGL_EMISSION, g_blackEmission);
            pglMaterialfv(PGL_FRONT, PGL_AMBIENT, m[-1].diffuse);
        }
        material = newMaterial;
    }
}

CarModel::CarModel()
{
}

CarModel::~CarModel()
{
}

void CarModel::drawBody()
{
    CarModelFile::Level *detail = &file->levels[level];
    pglEnable(PGL_CULL_FACE);
    pglEnable(PGL_LIGHTING);
    drawMeshPart(detail->mesh, Body);
    pglDisable(PGL_LIGHTING);
    pglDisable(PGL_CULL_FACE);
}

void CarModel::drawBodyUnculled()
{
    CarModelFile::Level *detail = &file->levels[level];
    pglEnable(PGL_LIGHTING);
    drawMeshPart(detail->mesh, Body);
    pglDisable(PGL_LIGHTING);
}

void CarModel::drawWheel()
{
    if (level >= 2)
        return;
    CarModelFile::Level *detail = &file->levels[level];
    pglEnable(PGL_CULL_FACE);
    pglEnable(PGL_LIGHTING);
    pglEnable(PGL_NORMALIZE);
    drawMeshPart(detail->mesh, Wheel);
    pglDisable(PGL_NORMALIZE);
    pglDisable(PGL_LIGHTING);
    pglDisable(PGL_CULL_FACE);
}

void CarModel::drawShadow()
{
    if (level >= 2)
        return;
    CarModelFile::Level *detail = &file->levels[level];
    unsigned int fogColor = pglFogColorPacked(0);
    pglPushMatrix();
    pgluOffsetClipPlanes(g_litShadowClipOffset);
    pgluTranslate(0.0f, g_litShadowLift, 0.0f);
    drawMeshPart(detail->mesh, Shadow);
    pglPopMatrix();
    pglFogColorPacked(fogColor);
}

int CarModel::selectLevel()
{
    float size = getMeshPartWidth(file->levels[0].mesh, Body);
    if (size > g_litFirstLevelSize)
        level = 0;
    else if (size > g_litSecondLevelSize)
        level = 1;
    else
        level = 2;
    return level;
}

extern const char g_carModelMaterialCallbackTypeName[];

extern "C" int *getCarModelMaterialCallbackTypeInfo()
{
    if (!__ti24CarModelMaterialCallback[0]) {
        getMaterialCallbackTypeInfo();
        __rtti_si(__ti24CarModelMaterialCallback, g_carModelMaterialCallbackTypeName,
                  (const std::type_info *)__ti16MaterialCallback);
    }
    return __ti24CarModelMaterialCallback;
}

/* The class declares no destructor. This is the one the compiler writes for it. */
extern "C" void destroyMaterialCallback(MaterialCallback *, int) __asm__("_$_16MaterialCallback");
extern "C" void destroyCarModelMaterialCallback(CarModelMaterialCallback *callback, int flags)
    __asm__("_$_24CarModelMaterialCallback");
extern "C" void destroyCarModelMaterialCallback(CarModelMaterialCallback *callback, int flags)
{
    destroyMaterialCallback(callback, flags);
}
