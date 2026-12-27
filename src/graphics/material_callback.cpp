/* PGLU material callback managing texture bank uploads, reflection maps, and strip materials. */
#include "pglu.h"
#include "app_display.h"
#include "material_callback.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

void MaterialCallback::uploadReflectionImage()
{
    imageAddress = g_appDisplay.allocateTextureMemory(0x8000, 0);
    pglWritePixels(imageAddress, PGL_PSMCT16, 256, 0, 0, 256, 256, (const unsigned char *)image);
    pglRequestTextureFlush();
}

void MaterialCallback::selectBank()
{
    bank = g_materialTextureBank;
    if (upload) {
        if (address >= 0) {
            pgluRemapTextures(textures[bank], address);
            pglPath(PGL_GIF_PATH);
            pgluAppendTextureUpload(textures[bank]->images);
            pglAppendInterruptTag(PGL_PATH_SIGNAL);
            pglPath(PGL_VIF_PATH);
            pglAppendInterruptTag(PGL_PATH_WAIT);
        } else {
            g_appDisplay.transientTextures.upload(textures[bank]);
        }
        pglRequestTextureFlush();
    }
}

void MaterialCallback::selectReflectionTexture()
{
    g_activeMaterialCallback->onMaterial(ReflectionTexture);
}

void MaterialCallback::setCurrentBank(int newBank)
{
    g_materialTextureBank = newBank;
}

MaterialCallback::MaterialCallback()
{
    initialize();
}

MaterialCallback::MaterialCallback(TexFile **sets, PgluMaterial *table, void *pixels)
{
    initialize();
    textures = sets;
    materials = table;
    image = (unsigned short *)pixels;
}

MaterialCallback::~MaterialCallback()
{
    releaseReflectionImage();
}

void MaterialCallback::initialize()
{
    bank = -1;
    texture = 0;
    material = 0;
    textures = 0;
    materials = 0;
    image = 0;
    address = -1;
    imageAddress = -1;
    upload = 1;
}

void MaterialCallback::resetSelection()
{
    bank = -1;
    texture = 0;
    material = 0;
}

void MaterialCallback::releaseReflectionImage()
{
    if (image && imageAddress >= 0)
        g_appDisplay.freeTextureMemory(imageAddress);
}

void MaterialCallback::setTextures(TexFile **sets)
{
    bank = -1;
    texture = 0;
    textures = sets;
}

void MaterialCallback::setTextureAddress(int newAddress)
{
    address = newAddress;
}

void MaterialCallback::allocateTextureMemory(int size)
{
    address = g_appDisplay.allocateTextureMemory(size, 0);
}

void MaterialCallback::freeTextureMemory()
{
    g_appDisplay.freeTextureMemory(address);
}

void MaterialCallback::setMaterials(PgluMaterial *table)
{
    materials = table;
    material = 0;
}

void MaterialCallback::setReflectionImage(void *pixels)
{
    image = (unsigned short *)pixels;
}

void MaterialCallback::setReflectionAddress(int newAddress)
{
    imageAddress = newAddress;
}

void MaterialCallback::dispatch(int id)
{
    g_activeMaterialCallback->onMaterial(id);
}

void MaterialCallback::onMaterial(int id)
{
    int newTexture = getMaterialIdTexture(id);
    int newMaterial = getMaterialIdMaterial(id);
    if (newTexture && newTexture != texture) {
        if (newTexture == ReflectionTexture) {
            if (image && imageAddress < 0)
                uploadReflectionImage();
            if (imageAddress < 0)
                return;
            pgluResetTextureState();
            pglTexImage(0, imageAddress, PGL_PSMCT16, 256);
            pglTexSize(256, 256);
            pglBlendFunc(PGL_BLEND_ADD_FIXED, 1.0f);
        } else {
            if (bank != g_materialTextureBank)
                selectBank();
            if (textures[bank])
                pgluSetTextureRegisters(textures[bank]->textures + newTexture - 1);
        }
        texture = newTexture;
    }
    if (newMaterial && newMaterial != material) {
        if (materials)
            pgluSetMaterial(materials + newMaterial - 1);
        material = newMaterial;
    }
}

void MaterialCallback::bind()
{
    g_activeMaterialCallback = this;
    if (address < 0)
        bank = -1;
    texture = 0;
    material = 0;
    pgluSetMaterialCallback(dispatch);
}

void MaterialCallback::disableUpload()
{
    upload = 0;
}

MaterialCallback *g_activeMaterialCallback = 0;
int g_materialTextureBank = -1;
