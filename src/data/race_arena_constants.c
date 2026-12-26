/* The virtual table and the type name of the pool for the course files, and a type name
 * that the units including control.h also carry.
 * Section: .rodata (0x002A51D0..0x002A5218, 72 bytes)
 */
#include "vtable.h"

extern char buildUnitArena64FreeList[] __asm__("buildFreeList__t9UnitArena1Ui64");
extern char destroyCourseUnitArena[] __asm__("_$_t9UnitArena1Ui64");
extern char __tft9UnitArena1Ui64[];

typedef struct UnitArena64Constants {
    struct VtableEntry vtable[3];
    char typeName[24];
    char controlDevicePortTypeName[24];
} UnitArena64Constants;

const UnitArena64Constants g_unitArena64Constants
    __attribute__((section(".rodata"), aligned(16))) = {
    /* 0x002a51d0 */
    {
        VTABLE_ENTRY(__tft9UnitArena1Ui64),
        VTABLE_ENTRY(destroyCourseUnitArena),
        VTABLE_ENTRY(buildUnitArena64FreeList)
    },
    /* 0x002a51e8 */
    "t9UnitArena1Ui64",
    /* 0x002a5200 */
    "17ControlDevicePort"
};

__asm__(".globl _vt$t9UnitArena1Ui64\n_vt$t9UnitArena1Ui64 = g_unitArena64Constants + 0\n");
__asm__(".globl g_unitArena64TypeName\ng_unitArena64TypeName = g_unitArena64Constants + 24\n");
