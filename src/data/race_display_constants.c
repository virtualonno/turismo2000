/* Virtual table of RaceDisplay. The type names beside it are copies left by the headers.
 * Section: .rodata (0x002A5220..0x002A5268, 72 bytes)
 */
#include "vtable.h"

extern char destroyRaceDisplay[] __asm__("_$_11RaceDisplay");
extern char draw__11RaceDisplayP17BackgroundSurfaceP11RaceContextP14RaceCameraBase[];
extern char __tf11RaceDisplay[];

struct RaceDisplayConstants {
    char controlDevicePortTypeName[24];
    struct VtableEntry raceDisplayVtable[3];
    char unitArena64TypeName[24];
};

const struct RaceDisplayConstants g_raceDisplayConstants
    __attribute__((section(".rodata"), aligned(16))) = {
    "17ControlDevicePort",
    {
        VTABLE_ENTRY(__tf11RaceDisplay),
        VTABLE_ENTRY(destroyRaceDisplay),
        VTABLE_ENTRY(draw__11RaceDisplayP17BackgroundSurfaceP11RaceContextP14RaceCameraBase)
    },
    "t9UnitArena1Ui64"
};

__asm__(".globl _vt$11RaceDisplay\n_vt$11RaceDisplay = g_raceDisplayConstants + 24\n");
