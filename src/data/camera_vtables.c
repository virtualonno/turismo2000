/* Virtual tables of the cameras of the race and of MenuCarCamera. The type names of other
 * classes between them are copies left by the headers, as is the format string.
 * Section: .rodata (0x002AAFD0..0x002AB1C0, 496 bytes)
 */
#include "camera.h"
#include "vtable.h"

extern char destroyCourseCamera[] __asm__("_$_12CourseCamera");
extern char updateMatrix__12CourseCameraP7Control[];
extern char getViewKind__12CourseCamera[];
extern char getFlags__12CourseCamera[];
extern char setProjection__12CourseCamerafffffff[];
extern char __tf12CourseCamera[];
extern char destroyRaceCameraBase[] __asm__("_$_14RaceCameraBase");
extern char updateMatrix__14RaceCameraBaseP7Control[];
extern char getViewKind__14RaceCameraBase[];
extern char setProjection__14RaceCameraBasefffffff[];
extern char __tf14RaceCameraBase[];
extern char destroyCameraSwitcher[] __asm__("_$_14CameraSwitcher");
extern char update__14CameraSwitcherP11RaceContextP9RaceInput[];
extern char applyProjection__14CameraSwitcher[];
extern char applyView__14CameraSwitcher[];
extern char __tf14CameraSwitcher[];
extern char update__13MenuCarCameraP7Control[];
extern char applyView__13MenuCarCamera[];
extern char __tf13MenuCarCamera[];
extern char destroyMenuCarCamera[] __asm__("_$_13MenuCarCamera");

struct CameraConstants {
    char controlDevicePortTypeName[24];
    struct VtableEntry courseCameraVtable[10];
    char courseCameraTypeName[16];
    char controlDevicePortTypeNameCopy[24];
    struct VtableEntry raceCameraBaseVtable[10];
    char raceCameraBaseTypeName[24];
    char raceCameraBaseControlDevicePortTypeName[24];
    struct VtableEntry cameraSwitcherVtable[6];
    char unitArena64TypeName[24];
    char cameraSwitcherTypeName[24];
    char cameraSwitcherControlDevicePortTypeName[24];
    char cameraSixFloatFormat[24];
    struct VtableEntry menuCarCameraVtable[5];
    char menuCarCameraTypeName[16];
    char menuCarCameraControlDevicePortTypeName[24];
};

const struct CameraConstants g_cameraConstants __attribute__((section(".rodata"), aligned(16))) = {
    "17ControlDevicePort",
    {
        VTABLE_ENTRY(__tf12CourseCamera),
        VTABLE_ENTRY(destroyCourseCamera),
        VTABLE_ENTRY(applyProjection__10CameraBase),
        VTABLE_ENTRY(applyView__14RaceCameraBase),
        VTABLE_ENTRY(update__10CameraBaseP7Control),
        VTABLE_ENTRY(updateMatrix__12CourseCameraP7Control),
        VTABLE_ENTRY(getViewKind__12CourseCamera),
        VTABLE_ENTRY(getFlags__12CourseCamera),
        VTABLE_ENTRY(setProjection__12CourseCamerafffffff),
        VTABLE_ENTRY(getCar__14RaceCameraBase)
    },
    "12CourseCamera",
    "17ControlDevicePort",
    {
        VTABLE_ENTRY(__tf14RaceCameraBase),
        VTABLE_ENTRY(destroyRaceCameraBase),
        VTABLE_ENTRY(applyProjection__10CameraBase),
        VTABLE_ENTRY(applyView__14RaceCameraBase),
        VTABLE_ENTRY(update__10CameraBaseP7Control),
        VTABLE_ENTRY(updateMatrix__14RaceCameraBaseP7Control),
        VTABLE_ENTRY(getViewKind__14RaceCameraBase),
        VTABLE_ENTRY(getFlags__14RaceCameraBase),
        VTABLE_ENTRY(setProjection__14RaceCameraBasefffffff),
        VTABLE_ENTRY(getCar__14RaceCameraBase)
    },
    "14RaceCameraBase",
    "17ControlDevicePort",
    {
        VTABLE_ENTRY(__tf14CameraSwitcher),
        VTABLE_ENTRY(destroyCameraSwitcher),
        VTABLE_ENTRY(applyProjection__14CameraSwitcher),
        VTABLE_ENTRY(applyView__14CameraSwitcher),
        VTABLE_ENTRY(update__10CameraBaseP7Control),
        VTABLE_ENTRY(update__14CameraSwitcherP11RaceContextP9RaceInput)
    },
    "t9UnitArena1Ui64",
    "14CameraSwitcher",
    "17ControlDevicePort",
    "(%f, %f, %f) %f %f %f\n",
    {
        VTABLE_ENTRY(__tf13MenuCarCamera),
        VTABLE_ENTRY(destroyMenuCarCamera),
        VTABLE_ENTRY(applyProjection__16SimpleCameraBase),
        VTABLE_ENTRY(applyView__13MenuCarCamera),
        VTABLE_ENTRY(update__13MenuCarCameraP7Control)
    },
    "13MenuCarCamera",
    "17ControlDevicePort"
};

__asm__(".globl _vt$12CourseCamera\n_vt$12CourseCamera = g_cameraConstants + 24\n");
__asm__(".globl g_courseCameraTypeName\ng_courseCameraTypeName = g_cameraConstants + 104\n");
__asm__(".globl _vt$14RaceCameraBase\n_vt$14RaceCameraBase = g_cameraConstants + 144\n");
__asm__(".globl g_raceCameraBaseTypeName\ng_raceCameraBaseTypeName = g_cameraConstants + 224\n");
__asm__(".globl _vt$14CameraSwitcher\n_vt$14CameraSwitcher = g_cameraConstants + 272\n");
__asm__(".globl g_cameraSwitcherTypeName\ng_cameraSwitcherTypeName = g_cameraConstants + 344\n");
__asm__(".globl _vt$13MenuCarCamera\n_vt$13MenuCarCamera = g_cameraConstants + 416\n");
__asm__(".globl g_menuCarCameraTypeName\ng_menuCarCameraTypeName = g_cameraConstants + 456\n");
