/* Virtual tables of OpeningImage and GameObject. The last type name is a copy left by a
 * header.
 * Section: .rodata (0x002A15B0..0x002A1618, 104 bytes)
 */
#include "vtable.h"

extern char update__12OpeningImage[];
extern char draw__12OpeningImageP17BackgroundSurface[];
extern char destroyOpeningImage[] __asm__("_$_12OpeningImage");
extern char __tf12OpeningImage[];
extern char destroyGameObject[] __asm__("_$_10GameObject");
extern char update__10GameObject[];
extern char draw__10GameObjectP17BackgroundSurface[];
extern char __tf10GameObject[];

struct BootConstants {
    struct VtableEntry openingImageVtable[4];
    char openingImageTypeName[16];
    struct VtableEntry gameObjectVtable[4];
    char controlDevicePortTypeName[24];
};

const struct BootConstants g_bootConstants __attribute__((section(".rodata"), aligned(16))) = {
    {
        VTABLE_ENTRY(__tf12OpeningImage),
        VTABLE_ENTRY(destroyOpeningImage),
        VTABLE_ENTRY(update__12OpeningImage),
        VTABLE_ENTRY(draw__12OpeningImageP17BackgroundSurface)
    },
    "12OpeningImage",
    {
        VTABLE_ENTRY(__tf10GameObject),
        VTABLE_ENTRY(destroyGameObject),
        VTABLE_ENTRY(update__10GameObject),
        VTABLE_ENTRY(draw__10GameObjectP17BackgroundSurface)
    },
    "17ControlDevicePort"
};

__asm__(".globl _vt$12OpeningImage\n_vt$12OpeningImage = g_bootConstants + 0\n");
__asm__(".globl g_openingImageTypeName\ng_openingImageTypeName = g_bootConstants + 32\n");
__asm__(".globl _vt$10GameObject\n_vt$10GameObject = g_bootConstants + 48\n");
