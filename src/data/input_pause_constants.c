/* Virtual tables of RaceInput and RacePause, the gains of the entries' sound and a line of
 * the pause menu. The type names between them are copies left by the headers.
 * Section: .rodata (0x002A52E0..0x002A5418, 312 bytes)
 */
#include "vtable.h"

extern char destroyRaceInput[] __asm__("_$_9RaceInput");
extern char __tf9RaceInput[];
extern char destroyRacePause[] __asm__("_$_9RacePause");
extern char update__9RacePauseP7Control[];
extern char draw__9RacePauseP17BackgroundSurfaceP11RaceContextP14RaceCameraBase[];
extern char __tf9RacePause[];

struct InputAndPauseConstants {
    char unitArenaName1[24];
    char controlDevicePortName1[24];
    char unitArenaName2[24];
    char controlDevicePortName2[24];
    struct VtableEntry raceInputVtable[7];
    char raceInputTypeName[16];
    char controlDevicePortName3[24];
    char unitArenaName3[24];
    char controlDevicePortName4[24];
    float entrySoundViewGains[6];
    char continueLabel[16];
    struct VtableEntry racePauseVtable[4];
};

const struct InputAndPauseConstants g_inputAndPauseConstants
    __attribute__((section(".rodata"), aligned(16))) = {
    "t9UnitArena1Ui64",
    "17ControlDevicePort",
    "t9UnitArena1Ui64",
    "17ControlDevicePort",
    {
        VTABLE_ENTRY(__tf9RaceInput),
        VTABLE_ENTRY(update__7Control),
        VTABLE_ENTRY(destroyRaceInput),
        VTABLE_ENTRY(getHeldButtons__7Control),
        VTABLE_ENTRY(getPressedButtons__7Control),
        VTABLE_ENTRY(getReleasedButtons__7Control),
        VTABLE_ENTRY(getAnalog__7ControlUi)
    },
    "9RaceInput",
    "17ControlDevicePort",
    "t9UnitArena1Ui64",
    "17ControlDevicePort",
    { 1.0f, 0.4f, 0.7f, 0.71999997f, 0.5f, 0.8f },
    "Continue",
    {
        VTABLE_ENTRY(__tf9RacePause),
        VTABLE_ENTRY(destroyRacePause),
        VTABLE_ENTRY(update__9RacePauseP7Control),
        VTABLE_ENTRY(draw__9RacePauseP17BackgroundSurfaceP11RaceContextP14RaceCameraBase)
    }
};

__asm__(".globl _vt$9RaceInput\n_vt$9RaceInput = g_inputAndPauseConstants + 96\n");
__asm__(".globl g_raceInputTypeName\ng_raceInputTypeName = g_inputAndPauseConstants + 152\n");
__asm__(".globl g_entrySoundViewGains\ng_entrySoundViewGains = g_inputAndPauseConstants + 240\n");
__asm__(".globl g_continueLabel\ng_continueLabel = g_inputAndPauseConstants + 264\n");
__asm__(".globl _vt$9RacePause\n_vt$9RacePause = g_inputAndPauseConstants + 280\n");
