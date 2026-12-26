/* The table of the menu sounds, the virtual table and the type name of TopMenu, and copies of a
 * type name and a string that headers left.
 * Section: .rodata (0x002A1768..0x002A1880, 280 bytes)
 */
#include "game_sound.h"
#include "vtable.h"

extern char __tfQ29gt2k_menu7TopMenu[];
extern char destroyTopMenu[] __asm__("_$_Q29gt2k_menu7TopMenu");
extern char update__Q29gt2k_menu7TopMenu[];
extern char draw__Q29gt2k_menu7TopMenuP17BackgroundSurface[];

struct TopMenuConstants {
    struct MenuSoundEffect soundEffects[13];
    struct VtableEntry vtable[4] __attribute__((aligned(8)));
    char typeName[24];
    char controlDevicePortTypeName[32];
    char cameraFormat[32];
};

const struct TopMenuConstants g_topMenuConstants
    __attribute__((section(".rodata"), aligned(8))) = {
    /* soundEffects */
    {
        { 0, 0, 1 }, { 0, 2, 3 }, { 0, 4, 4 }, { 0, 5, 5 }, { 1, 0, 0 },
        { 1, 1, 1 }, { 1, 2, 2 }, { 1, 3, 4 }, { 1, 5, 5 }, { 1, 6, 6 },
        { 1, 7, 7 }, { 1, 8, 9 }, { 1, 10, 10 }
    },
    /* vtable */
    {
        VTABLE_ENTRY(__tfQ29gt2k_menu7TopMenu),
        VTABLE_ENTRY(destroyTopMenu),
        VTABLE_ENTRY(update__Q29gt2k_menu7TopMenu),
        VTABLE_ENTRY(draw__Q29gt2k_menu7TopMenuP17BackgroundSurface)
    },
    /* typeName */
    "Q29gt2k_menu7TopMenu",
    /* controlDevicePortTypeName */
    "17ControlDevicePort",
    /* cameraFormat */
    "(%f, %f, %f) %f %f %f\n"
};

__asm__(".globl g_menuSoundEffects\ng_menuSoundEffects = g_topMenuConstants + 0\n");
__asm__(".globl _vt$Q29gt2k_menu7TopMenu\n_vt$Q29gt2k_menu7TopMenu = g_topMenuConstants + 160\n");
__asm__(".globl g_topMenuTypeName\ng_topMenuTypeName = g_topMenuConstants + 192\n");
