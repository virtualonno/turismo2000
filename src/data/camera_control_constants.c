/* Virtual tables of AutomobileCamera and CameraBase, and the places of the camera on a car.
 * The type names between them are copies left by the headers.
 * Section: .rodata (0x002AAE50..0x002AAFC0, 368 bytes)
 */
#include "camera.h"
#include "vtable.h"

extern char destroyAutomobileCamera[] __asm__("_$_16AutomobileCamera");
extern char updateMatrix__16AutomobileCameraP7Control[];
extern char getViewKind__16AutomobileCamera[];
extern char setProjection__16AutomobileCamerafffffff[];
extern char __tf16AutomobileCamera[];
extern char destroyCameraBase[] __asm__("_$_10CameraBase");
extern char __tf10CameraBase[];

struct CameraAndControlDeviceConstants {
    char controlDevicePortTypeName1[24];
    char controlDevicePortTypeName2[24];
    char controlDevicePortTypeName3[24];
    char unitArena64TypeName1[24];
    char controlDevicePortTypeName4[24];
    char unitArena64TypeName2[24];
    char controlDevicePortTypeName5[24];
    struct {
        float x, y, z;
        int stabilize;
    } automobileCameraViews[2];
    struct VtableEntry automobileCameraVtable[10];
    char automobileCameraTypeName[24];
    char controlDevicePortTypeName6[24];
    struct VtableEntry cameraBaseVtable[5];
};

const struct CameraAndControlDeviceConstants g_cameraAndControlDeviceConstants
    __attribute__((section(".rodata"), aligned(16))) = {
    "17ControlDevicePort",
    "17ControlDevicePort",
    "17ControlDevicePort",
    "t9UnitArena1Ui64",
    "17ControlDevicePort",
    "t9UnitArena1Ui64",
    "17ControlDevicePort",
    {
        { 0.0f, -0.8f, 0.0f, 0 },       /* in the car */
        { 0.0f, -1.5f, -5.0f, 1 }       /* behind it */
    },
    {
        VTABLE_ENTRY(__tf16AutomobileCamera),
        VTABLE_ENTRY(destroyAutomobileCamera),
        VTABLE_ENTRY(applyProjection__10CameraBase),
        VTABLE_ENTRY(applyView__14RaceCameraBase),
        VTABLE_ENTRY(update__10CameraBaseP7Control),
        VTABLE_ENTRY(updateMatrix__16AutomobileCameraP7Control),
        VTABLE_ENTRY(getViewKind__16AutomobileCamera),
        VTABLE_ENTRY(getFlags__14RaceCameraBase),
        VTABLE_ENTRY(setProjection__16AutomobileCamerafffffff),
        VTABLE_ENTRY(getCar__14RaceCameraBase)
    },
    "16AutomobileCamera",
    "17ControlDevicePort",
    {
        VTABLE_ENTRY(__tf10CameraBase),
        VTABLE_ENTRY(destroyCameraBase),
        VTABLE_ENTRY(applyProjection__10CameraBase),
        VTABLE_ENTRY(applyView__10CameraBase),
        VTABLE_ENTRY(update__10CameraBaseP7Control)
    }
};

__asm__(".globl g_automobileCameraViews\ng_automobileCameraViews = g_cameraAndControlDeviceConstants + 168\n");
__asm__(".globl _vt$16AutomobileCamera\n_vt$16AutomobileCamera = g_cameraAndControlDeviceConstants + 200\n");
__asm__(".globl g_automobileCameraTypeName\ng_automobileCameraTypeName = g_cameraAndControlDeviceConstants + 280\n");
__asm__(".globl _vt$10CameraBase\n_vt$10CameraBase = g_cameraAndControlDeviceConstants + 328\n");
