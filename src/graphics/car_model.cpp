/* Relocates car archives and renders selected car meshes, materials, lights, and detail levels. */
#include "pglu.h"
#include "app_display.h"
#include "c_library.h"
#include "car_model.h"
#include "ee_scalar.h"
#include "volume.h"
#include "vtable.h"
#include <eekernel.h>

EMIT_HEADER_STRINGS;

struct CarModelArchive {
    unsigned int base;
    CarModelFile *cars[6];
};

static CarModelArchive *g_carModels = 0;

/* Relocates each available detail level's mesh and texture file from archive-relative addresses and maps its textures. */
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

static int g_carColorCounts[6] __attribute__((aligned(8))) = { 5, 8, 5, 5, 7, 12 };
static int g_carDefaultColors[6] = { 0, 5, 1, 3, 6, 9 };
static float g_blackEmission[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

/* Loads the car archive, computes its relocation delta, and relocates all six car files. */
extern "C" void loadCarModels(const char *name)
{
    g_carModels = (CarModelArchive *)loadVolumeFile(name, 0, 0);
    int offset = (unsigned int)g_carModels - g_carModels->base;
    for (int i = 0; i < 6; ++i) {
        RELOCATE(g_carModels->cars[i], offset);
        relocateCarModelFile(g_carModels->cars[i]);
    }
}

/* Frees the loaded car archive and clears the global archive pointer. */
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
    pgluOffsetClipPlanes(0.005f);
    pgluTranslate(0.0f, 0.02f, 0.0f);
    drawMeshPart(detail->mesh, Shadow);
    pglPopMatrix();
    pglFogColorPacked(fogColor);
}

int CarModel::selectLevel()
{
    float size = getMeshPartWidth(file->levels[0].mesh, Body);
    if (size > 0.2f)
        level = 0;
    else if (size > 0.1f)
        level = 1;
    else
        level = 2;
    return level;
}
