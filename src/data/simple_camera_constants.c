/* Virtual table of SimpleCameraBase. The last type name is a copy left by a header.
 * Section: .rodata (0x002AB1D8..0x002AB230, 88 bytes)
 */
#include "camera.h"
#include "vtable.h"

extern char update__16SimpleCameraBaseP7Control[];
extern char __tf16SimpleCameraBase[];
extern char destroySimpleCameraBase[] __asm__("_$_16SimpleCameraBase");

struct SimpleCameraConstants {
    struct VtableEntry simpleCameraBaseVtable[5];
    char simpleCameraBaseTypeName[24];
    char controlDevicePortTypeName[24];
};

const struct SimpleCameraConstants g_simpleCameraConstants
    __attribute__((section(".rodata"), aligned(8))) = {
    {
        VTABLE_ENTRY(__tf16SimpleCameraBase),
        VTABLE_ENTRY(destroySimpleCameraBase),
        VTABLE_ENTRY(applyProjection__16SimpleCameraBase),
        VTABLE_ENTRY(applyView__10CameraBase),
        VTABLE_ENTRY(update__16SimpleCameraBaseP7Control)
    },
    "16SimpleCameraBase",
    "17ControlDevicePort"
};

__asm__(".globl g_simpleCameraBaseTypeName\ng_simpleCameraBaseTypeName = g_simpleCameraConstants + 40\n");
