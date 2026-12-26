/* The virtual table and the type name of the memory pool's base class.
 * Section: .rodata (0x002AB980..0x002AB9B0, 48 bytes)
 */
#include "vtable.h"

extern char destroyUnitArenaBase[] __asm__("_$_14_UnitArenaBase");
extern char __tf14_UnitArenaBase[];

typedef struct UnitArenaBaseConstants {
    struct VtableEntry vtable[3];
    char typeName[24];
} UnitArenaBaseConstants;

const UnitArenaBaseConstants g_unitArenaBaseConstants
    __attribute__((section(".rodata"), aligned(16))) = {
    /* 0x002ab980 */
    {
        VTABLE_ENTRY(__tf14_UnitArenaBase),
        VTABLE_ENTRY(destroyUnitArenaBase),
        VTABLE_PURE                             /* buildFreeList */
    },
    /* 0x002ab998 */
    "14_UnitArenaBase"
};

__asm__(".globl _vt$14_UnitArenaBase\n_vt$14_UnitArenaBase = g_unitArenaBaseConstants + 0\n");
__asm__(".globl g_unitArenaBaseTypeName\ng_unitArenaBaseTypeName = g_unitArenaBaseConstants + 24\n");
