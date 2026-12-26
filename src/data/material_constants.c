/* The virtual table and the type name of CarModelMaterialCallback.
 * Section: .rodata (0x002ABAA0..0x002ABAD8, 56 bytes)
 */
#include "vtable.h"

extern char __tf24CarModelMaterialCallback[];
extern char destroyCarModelMaterialCallback[] __asm__("_$_24CarModelMaterialCallback");
extern char onMaterial__24CarModelMaterialCallbacki[];

struct CarModelMaterialCallbackConstants {
    struct VtableEntry vtable[3];
    char typeName[32];
};

const struct CarModelMaterialCallbackConstants g_carModelMaterialCallbackConstants
    __attribute__((section(".rodata"), aligned(16))) = {
    {
        VTABLE_ENTRY(__tf24CarModelMaterialCallback),
        VTABLE_ENTRY(destroyCarModelMaterialCallback),
        VTABLE_ENTRY(onMaterial__24CarModelMaterialCallbacki)
    },
    "24CarModelMaterialCallback"
};

__asm__(".globl _vt$24CarModelMaterialCallback\n_vt$24CarModelMaterialCallback = g_carModelMaterialCallbackConstants + 0\n");
__asm__(".globl g_carModelMaterialCallbackTypeName\ng_carModelMaterialCallbackTypeName = g_carModelMaterialCallbackConstants + 24\n");
