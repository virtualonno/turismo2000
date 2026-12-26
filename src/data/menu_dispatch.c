/* Menu virtual tables, RTTI type names, transition scripts, and blur tap offsets.
 * Includes per-TU duplicate template vtables and inline strings emitted across menu units.
 * Section: .rodata (0x002A1900..0x002A50F0, 14320 bytes)
 */
#include "menu_script.h"
#include "vtable.h"

extern char __tfQ29gt2k_menu6TexEnd[];
extern char destroyTexEnd[] __asm__("_$_Q29gt2k_menu6TexEnd");
extern char update__Q29gt2k_menu6Object[];
extern char draw__Q29gt2k_menu6TexEnd[];
extern char afterDraw__Q29gt2k_menu6Object[];
extern char onRemove__Q29gt2k_menu6Object[];
extern char __tfQ29gt2k_menu8TexBegin[];
extern char destroyTexBegin[] __asm__("_$_Q29gt2k_menu8TexBegin");
extern char draw__Q29gt2k_menu8TexBegin[];
extern char __tfQ29gt2k_menut5Image1i2[];
extern char destroyImage2[] __asm__("_$_Q29gt2k_menut5Image1i2");
extern char updateMenuTransitive2[];
extern char draw__Q29gt2k_menu8Drawable[];
extern char __tfQ29gt2k_menut10Transitive1i2[];
extern char destroyTransitive2[] __asm__("_$_Q29gt2k_menut10Transitive1i2");
extern char __tfQ29gt2k_menut9Rectangle1i1[];
extern char destroySingleTrackRectangle[] __asm__("_$_Q29gt2k_menut9Rectangle1i1");
extern char updateMenuTransitive1[];
extern char __tfQ29gt2k_menut5Image1i1[];
extern char destroyImage1[] __asm__("_$_Q29gt2k_menut5Image1i1");
extern char __tfQ29gt2k_menut10Transitive1i1[];
extern char destroyTransitive1[] __asm__("_$_Q29gt2k_menut10Transitive1i1");
extern char __tfQ29gt2k_menu14TaikenSequence[];
extern char destroyTaikenSequence[] __asm__("_$_Q29gt2k_menu14TaikenSequence");
extern char update__Q29gt2k_menu14TaikenSequence[];
extern char draw__Q29gt2k_menu14TaikenSequence[];
extern char __tfQ29gt2k_menu9RulerMpeg[];
extern char destroyRulerMpeg[] __asm__("_$_Q29gt2k_menu9RulerMpeg");
extern char draw__Q29gt2k_menu9RulerMpeg[];
extern char __tfQ29gt2k_menu9RulerUnit[];
extern char destroyRulerUnit[] __asm__("_$_Q29gt2k_menu9RulerUnit");
extern char draw__Q29gt2k_menu9RulerUnit[];
extern char __tfQ29gt2k_menu15SelectColorUnit[];
extern char destroySelectColorUnit[] __asm__("_$_Q29gt2k_menu15SelectColorUnit");
extern char update__Q29gt2k_menu15SelectColorUnit[];
extern char draw__Q29gt2k_menu15SelectColorUnit[];
extern char __tfQ29gt2k_menu5Model[];
extern char destroyModel[] __asm__("_$_Q29gt2k_menu5Model");
extern char update__Q29gt2k_menu5Model[];
extern char draw__Q29gt2k_menu5Model[];
extern char __tfQ29gt2k_menu9MpegImage[];
extern char destroyMpegImage[] __asm__("_$_Q29gt2k_menu9MpegImage");
extern char draw__Q29gt2k_menu9MpegImage[];
extern char __tfQ29gt2k_menu9SideRuler[];
extern char destroySideRuler[] __asm__("_$_Q29gt2k_menu9SideRuler");
extern char update__Q29gt2k_menu9SideRuler[];
extern char draw__Q29gt2k_menu9SideRuler[];
extern char __tfQ29gt2k_menu9PeakLight[];
extern char destroyPeakLight[] __asm__("_$_Q29gt2k_menu9PeakLight");
extern char draw__Q29gt2k_menu9PeakLight[];
extern char __tfQ29gt2k_menu9CameraMan[];
extern char destroyCameraMan[] __asm__("_$_Q29gt2k_menu9CameraMan");
extern char update__Q29gt2k_menu9CameraMan[];
extern char __tfQ29gt2k_menu5Timer[];
extern char destroyTimer[] __asm__("_$_Q29gt2k_menu5Timer");
extern char update__Q29gt2k_menu5Timer[];
extern char draw__Q29gt2k_menu6Object[];
extern char __tfQ29gt2k_menu6Blur2D[];
extern char destroyBlur2D[] __asm__("_$_Q29gt2k_menu6Blur2D");
extern char draw__Q29gt2k_menu6Blur2D[];
extern char __tfQ29gt2k_menu8Drawable[];
extern char destroyDrawable[] __asm__("_$_Q29gt2k_menu8Drawable");
extern char __tfQ29gt2k_menu10ObjectRoot[];
extern char destroyObjectRoot[] __asm__("_$_Q29gt2k_menu10ObjectRoot");
extern char update__Q29gt2k_menu10ObjectRoot[];
extern char draw__Q29gt2k_menu10ObjectRoot[];
extern char __tfQ29gt2k_menu6Object[];
extern char destroyObject[] __asm__("_$_Q29gt2k_menu6Object");

struct TaikenSequenceConstants {
    struct VtableEntry texEndVtable[6];
    struct VtableEntry texBeginVtable[6];
    struct VtableEntry image2Vtable[6];
    struct VtableEntry transitive2Vtable[6];
    struct VtableEntry rectangle1Vtable[6];
    struct VtableEntry image1Vtable[6];
    struct VtableEntry transitive1Vtable[6];
    struct VtableEntry vtable[6];
    char texEndTypeName[24];
    char texBeginTypeName[24];
    char image2TypeName[24];
    char transitive2TypeName[32];
    char rectangle1TypeName[32];
    char image1TypeName[24];
    char transitive1TypeName[32];
    char typeName[32];
    char displayMpegTypeName[16];
    char controlDevicePortTypeName[24];
};

struct MenuScripts {
    struct MenuScriptCommand fadeInScript[4];
    struct MenuScriptCommand fadeOutScript[5];
    struct MenuScriptCommand upperGradientScript[6];
    struct MenuScriptCommand lowerGradientScript[6];
    struct MenuScriptCommand backdropImage0Script[6];
    struct MenuScriptCommand backdropImage10Script[3];
    struct MenuScriptCommand carFadeInScript[3];
    struct MenuScriptCommand reflectionFadeInScript[3];
    struct MenuScriptCommand cameraApproachScript[7];
    struct MenuScriptCommand carFadeOutScript[2];
    struct MenuScriptCommand reflectionFadeOutScript[2];
    struct MenuScriptCommand carDimScript[3];
    struct MenuScriptCommand reflectionDimScript[3];
    struct MenuScriptCommand carBrightenScript[3];
    struct MenuScriptCommand reflectionBrightenScript[3];
    struct MenuScriptCommand sideRulerPlaceScript[4];
    struct MenuScriptCommand sideRulerFadeOutScript[4];
    struct MenuScriptCommand sideRulerFadeInScript[3];
    struct MenuScriptCommand movieFadeInScript[4];
    struct MenuScriptCommand titleLogoFadeInScript[4];
    struct MenuScriptCommand pressStartFadeInScript[7];
    struct MenuScriptCommand pressStartLightScript[6];
    struct MenuScriptCommand titleLogoFadeOutScript[4];
    struct MenuScriptCommand pressStartCollapseScript[4];
    struct MenuScriptCommand titleLightBurstScript[7];
    struct MenuScriptCommand colorSwatchPlaceScript[3];
    struct MenuScriptCommand colorNamePlaceScript[3];
    struct MenuScriptCommand colorNameCollapseScript[3];
    struct MenuScriptCommand colorNameLightScript[6];
    struct MenuScriptCommand colorLightBurstScript[7];
    struct MenuScriptCommand captionSpawnScript[5];
    struct MenuScriptCommand captionStopScript[2];
    struct MenuScriptCommand captionImage21Script[6];
    struct MenuScriptCommand captionImage6Script[7];
    struct MenuScriptCommand cornerImage8FadeInScript[4];
    struct MenuScriptCommand cornerImage8FadeOutScript[2];
    struct MenuScriptCommand cornerImage4FadeInScript[4];
    struct MenuScriptCommand cornerImage4FadeOutScript[2];
    struct MenuScriptCommand risingImageSpawnScript[11];
    struct MenuScriptCommand risingImageStopScript[3];
    struct MenuScriptCommand risingImageFadeScript[5];
    struct MenuScriptCommand risingImage3Script[3];
    struct MenuScriptCommand risingImage17Script[3];
    struct MenuScriptCommand risingImage15Script[3];
    struct MenuScriptCommand risingImage7Script[3];
    struct MenuScriptCommand risingImage5Script[3];
    struct MenuScriptCommand normalItemPlaceScript[3];
    struct MenuScriptCommand racingItemPlaceScript[3];
    struct MenuScriptCommand itemHighlightScript[3];
    struct MenuScriptCommand itemDimScript[2];
    struct MenuScriptCommand variantCollapseScript[3];
    struct MenuScriptCommand blurGrowScript[3];
    struct MenuScriptCommand blurShrinkScript[3];
    struct MenuScriptCommand automaticItemPlaceScript[3];
    struct MenuScriptCommand manualItemPlaceScript[3];
    struct MenuScriptCommand transmissionCollapseScript[3];
    struct MenuScriptCommand vibrationOffItemPlaceScript[3];
    struct MenuScriptCommand vibrationOnItemPlaceScript[3];
    struct MenuScriptCommand vibrationTitlePlaceScript[3];
    struct MenuScriptCommand vibrationCollapseScript[4];
};

struct RulerMpegConstants {
    struct VtableEntry vtable[6];
    char typeName[24];
    char image1TypeName[24];
    char transitive1TypeName[32];
    char displayMpegTypeName[16];
    struct VtableEntry transitive1Vtable[6];
};

struct RulerUnitConstants {
    struct VtableEntry vtable[6];
    char typeName[24];
    char image1TypeName[24];
    char transitive1TypeName[32];
    struct VtableEntry transitive1Vtable[6];
};

struct SelectColorUnitConstants {
    struct VtableEntry vtable[6];
    char typeName[32];
    char rectangle1TypeName[32];
    char image1TypeName[24];
    char transitive1TypeName[32];
    struct VtableEntry rectangle1Vtable[6];
    struct VtableEntry image1Vtable[6];
    struct VtableEntry transitive1Vtable[6];
};

struct MenuCameraUnitConstants {
    char cameraFormat[24];
    struct VtableEntry vtable[6];
    char typeName[24];
    char transitive1TypeName[32];
    char controlDevicePortTypeName[24];
    struct VtableEntry transitive1Vtable[6];
};

struct MpegImageConstants {
    struct VtableEntry vtable[6];
    char typeName[24];
    char transitive1TypeName[32];
    char displayMpegTypeName[16];
    struct VtableEntry transitive1Vtable[6];
};

struct SideRulerConstants {
    struct VtableEntry vtable[6];
    char typeName[24];
    char image1TypeName[24];
    char transitive1TypeName[32];
    char controlDevicePortTypeName[24];
    struct VtableEntry transitive1Vtable[6];
};

struct PeakLightConstants {
    struct VtableEntry vtable[6];
    char typeName[24];
    char transitive1TypeName[32];
    struct VtableEntry transitive1Vtable[6];
};

struct MenuTimerConstants {
    struct VtableEntry vtable[6];
    char typeName[24];
};

struct MenuShowroomConstants {
    char cameraFormat[24];
    float blurOffsets[8][2];
    char controlDevicePortTypeName[24];
    char displayMpegTypeName[16];
};

struct Blur2DConstants {
    struct VtableEntry vtable[6];
    char typeName[24];
    char transitive1TypeName[32];
    struct VtableEntry transitive1Vtable[6];
    float offsets[8][2];
};

struct DrawableConstants {
    float sampleOffsets[16][2];
    struct VtableEntry vtable[6];
    char typeName[24];
};

struct MenuObjectConstants {
    struct VtableEntry rootVtable[6];
    struct VtableEntry vtable[6];
    char rootTypeName[32];
};

struct MenuConstants {
    struct TaikenSequenceConstants taikenSequence;
    struct MenuScripts scripts;
    struct RulerMpegConstants rulerMpeg;
    struct RulerUnitConstants rulerUnit;
    struct SelectColorUnitConstants selectColorUnit;
    struct MenuCameraUnitConstants model;
    struct MpegImageConstants mpegImage;
    struct SideRulerConstants sideRuler;
    struct PeakLightConstants peakLight;
    struct MenuCameraUnitConstants cameraMan;
    struct MenuTimerConstants timer;
    struct MenuShowroomConstants showroom;
    struct Blur2DConstants blur2D;
    struct DrawableConstants drawable;
    struct MenuObjectConstants object;
};

const struct MenuConstants g_menuConstants __attribute__((section(".rodata"), aligned(64))) = {
    /* taikenSequence */
    {
        /* texEndVtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu6TexEnd),
            VTABLE_ENTRY(destroyTexEnd),
            VTABLE_ENTRY(update__Q29gt2k_menu6Object),
            VTABLE_ENTRY(draw__Q29gt2k_menu6TexEnd),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* texBeginVtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu8TexBegin),
            VTABLE_ENTRY(destroyTexBegin),
            VTABLE_ENTRY(update__Q29gt2k_menu6Object),
            VTABLE_ENTRY(draw__Q29gt2k_menu8TexBegin),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* image2Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut5Image1i2),
            VTABLE_ENTRY(destroyImage2),
            VTABLE_ENTRY(updateMenuTransitive2),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* transitive2Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i2),
            VTABLE_ENTRY(destroyTransitive2),
            VTABLE_ENTRY(updateMenuTransitive2),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* rectangle1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut9Rectangle1i1),
            VTABLE_ENTRY(destroySingleTrackRectangle),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* image1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut5Image1i1),
            VTABLE_ENTRY(destroyImage1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu14TaikenSequence),
            VTABLE_ENTRY(destroyTaikenSequence),
            VTABLE_ENTRY(update__Q29gt2k_menu14TaikenSequence),
            VTABLE_ENTRY(draw__Q29gt2k_menu14TaikenSequence),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* texEndTypeName */
        "Q29gt2k_menu6TexEnd",
        /* texBeginTypeName */
        "Q29gt2k_menu8TexBegin",
        /* image2TypeName */
        "Q29gt2k_menut5Image1i2",
        /* transitive2TypeName */
        "Q29gt2k_menut10Transitive1i2",
        /* rectangle1TypeName */
        "Q29gt2k_menut9Rectangle1i1",
        /* image1TypeName */
        "Q29gt2k_menut5Image1i1",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* typeName */
        "Q29gt2k_menu14TaikenSequence",
        /* displayMpegTypeName */
        "11displayMpeg",
        /* controlDevicePortTypeName */
        "17ControlDevicePort"
    },
    /* scripts */
    {
        /* fadeInScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, 0.0f, MENU_WIDTH, MENU_HEIGHT } },
            { MENU_SCRIPT_SET_COLOR, { }, { 0.0f, 0.0f, 0.0f, 1.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -1.0f, 1.0f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* fadeOutScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, 0.0f, MENU_WIDTH, MENU_HEIGHT } },
            { MENU_SCRIPT_SET_COLOR, { }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 2.0f, 0.5f }, 1 },
            { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* upperGradientScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, -22.5f, 141.85715f, 55.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 2 } }, { 0.7f, 0.7f, 0.7f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 3 } }, { 0.7f, 0.7f, 0.7f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* lowerGradientScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, 21.5f, 141.85715f, 33.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.7f, 0.7f, 0.7f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.7f, 0.7f, 0.7f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 2 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 3 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* backdropImage0Script */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, 32.0f, 65.0f, 20.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.3f, 0.3f, 0.5f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.3f, 0.3f, 0.5f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 2 } }, { 0.3f, 0.3f, 0.5f, 0.5f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 3 } }, { 0.3f, 0.3f, 0.5f, 0.5f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* backdropImage10Script */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, 34.0f, 10.0f, 12.0f } },
            { MENU_SCRIPT_SET_COLOR, { }, { 0.5f, 0.5f, 0.5f, 0.5f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* carFadeInScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 1.0f, 1.0f, 1.0f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* reflectionFadeInScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.6f, 0.6f, 0.6f, 0.6f, 0.5f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* cameraApproachScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 2.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_MOVE_TO, { }, { 5.0f, 0.0f, 2.0f }, 1 },
            { MENU_SCRIPT_MOVE_TO, { }, { 6.0f, 0.0f, 1.5f }, 1 },
            { MENU_SCRIPT_MOVE_TO, { }, { 6.5f, 0.0f, 1.0f }, 1 },
            { MENU_SCRIPT_MOVE_TO, { }, { 6.75f, 0.0f, 0.75f }, 1 },
            { MENU_SCRIPT_MOVE_TO, { }, { 7.0f, 0.0f, 0.5f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* carFadeOutScript */
        {
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -1.0f, 1.0f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* reflectionFadeOutScript */
        {
            { MENU_SCRIPT_STEP_COLOR, { }, { -0.3f, -0.3f, -0.3f, -0.3f, 1.0f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* carDimScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 1.0f, 1.0f, 1.0f, 1.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -0.3f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* reflectionDimScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 0.3f, 0.3f, 0.3f, 0.3f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { -0.15f, -0.15f, -0.15f, -0.15f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* carBrightenScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 1.0f, 1.0f, 1.0f, 0.7f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 0.3f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* reflectionBrightenScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 0.15f, 0.15f, 0.15f, 0.15f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.15f, 0.15f, 0.15f, 0.15f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* sideRulerPlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { -66.42857f, 0.0f, 10.0f, 100.0f } },
            { MENU_SCRIPT_SET_COLOR, { }, { 1.0f, 1.0f, 1.0f, 0.5f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 14.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* sideRulerFadeOutScript */
        {
            { MENU_SCRIPT_WAIT, { }, { 1.0f }, 1 },
            { MENU_SCRIPT_SET_COLOR, { }, { 1.0f, 1.0f, 1.0f, 0.5f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -0.5f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* sideRulerFadeInScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 1.0f, 1.0f, 1.0f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 0.5f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* movieFadeInScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, -25.0f, MENU_WIDTH, 50.0f } },
            { MENU_SCRIPT_SET_COLOR, { }, { 0.71f, 0.44f, 0.324f, 0.0f } },
            { MENU_SCRIPT_STEP_VERTEX_COLORS, { { 0, 1 } }, { 0.0f, 0.0f, 0.0f, 0.5f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* titleLogoFadeInScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, -18.0f, 74.0f, 40.0f } },
            { MENU_SCRIPT_SET_COLOR, { }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.5f, 0.5f, 0.5f, 0.8f, 0.5f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* pressStartFadeInScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, 17.0f, 24.0f, 3.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.25f, 0.25f, 0.25f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.25f, 0.25f, 0.25f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 2 } }, { 0.5f, 0.5f, 0.5f, 0.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 3 } }, { 0.5f, 0.5f, 0.5f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* pressStartLightScript */
        {
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.8f, 1.0f, 1.0f, 1.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 4.0f, 4.0f, 2.0f, 0.0f } },
            { MENU_SCRIPT_SET_RECT, { }, { -15.0f, 17.0f, 2.5f, 0.0f } },
            { MENU_SCRIPT_MOVE_TO, { }, { 15.0f, 17.0f, 20.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { -2 } } }
        },
        /* titleLogoFadeOutScript */
        {
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -0.25f, 0.5f }, 1 },
            { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -0.25f, 0.5f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* pressStartCollapseScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 1.0f, 1.0f, 1.0f, 1.0f } },
            { MENU_SCRIPT_WAIT, { }, { 0.25f }, 1 },
            { MENU_SCRIPT_SCALE_TO, { }, { 24.0f, 0.0f, 8.0f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* titleLightBurstScript */
        {
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.4f, 0.5f, 0.5f, 1.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 4.0f, 4.0f, 1.0f, 0.0f } },
            { MENU_SCRIPT_SET_RECT, { }, { -11.0f, 17.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SCALE_TO, { }, { 2.5f, 0.0f, 20.0f }, 1 },
            { MENU_SCRIPT_STEP_COLOR, { }, { -1.6f, -2.0f, -2.0f, -2.0f, 0.5f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* colorSwatchPlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { -55.0f, 0.0f, 6.0f, 6.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 10.142857f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* colorNamePlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { -40.0f, 0.0f, 40.0f, 3.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 30.071426f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* colorNameCollapseScript */
        {
            { MENU_SCRIPT_SCALE_TO, { }, { 40.0f, 0.0f, 10.0f }, 1 },
            { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* colorNameLightScript */
        {
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.8f, 1.0f, 1.0f, 1.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 4.0f, 4.0f, 2.0f, 0.0f } },
            { MENU_SCRIPT_SET_RECT, { }, { -60.0f, 30.071426f, 2.5f, 0.0f } },
            { MENU_SCRIPT_MOVE_TO, { }, { -20.0f, 30.071426f, 20.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { -2 } } }
        },
        /* colorLightBurstScript */
        {
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.4f, 0.5f, 0.5f, 1.0f } },
            { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 4.0f, 4.0f, 1.0f, 0.0f } },
            { MENU_SCRIPT_SET_RECT, { }, { -60.0f, 30.071426f, 2.5f, 0.0f } },
            { MENU_SCRIPT_SCALE_TO, { }, { 2.5f, 0.0f, 20.0f }, 1 },
            { MENU_SCRIPT_STEP_COLOR, { }, { -1.6f, -2.0f, -2.0f, -2.0f, 0.5f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* captionSpawnScript */
        {
            { MENU_SCRIPT_CALL, { callback: createMenuCaptionImage21 } },
            { MENU_SCRIPT_WAIT, { }, { 3.0f }, 1 },
            { MENU_SCRIPT_CALL, { callback: createMenuCaptionImage6 } },
            { MENU_SCRIPT_WAIT, { }, { 3.0f }, 1 },
            { MENU_SCRIPT_RESTART }
        },
        /* captionStopScript */
        {
            { MENU_SCRIPT_WAIT, { }, { 3.0f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* captionImage21Script */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 30.0f, -25.0f, 50.0f, 15.0f } },
            { MENU_SCRIPT_SET_COLOR, { }, { 0.5f, 0.5f, 0.5f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
            { MENU_SCRIPT_WAIT, { }, { 2.0f }, 1 },
            { MENU_SCRIPT_SCALE_BY, { }, { 0.0f, -30.0f, 0.5f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* captionImage6Script */
        {
            { MENU_SCRIPT_SET_PARAMS, { }, { 0.1f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SET_RECT, { }, { 30.0f, -25.0f, 50.0f, 0.0f } },
            { MENU_SCRIPT_SCALE_BY, { }, { 0.0f, 32.0f, 0.25f }, 1 },
            { MENU_SCRIPT_WAIT, { }, { 2.25f }, 1 },
            { MENU_SCRIPT_STEP_STEP, { }, { 6.0f, 2.0f, 0.5f }, 1 },
            { MENU_SCRIPT_STEP_PARAMS, { }, { -0.2f, 0.0f, 0.0f, 0.0f, 0.5f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* cornerImage8FadeInScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 41.0f, 35.0f, 12.0f, 12.0f } },
            { MENU_SCRIPT_SET_COLOR, { }, { 0.5f, 0.5f, 0.5f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 0.5f, 2.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* cornerImage8FadeOutScript */
        {
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -0.5f, 2.0f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* cornerImage4FadeInScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 55.0f, 35.0f, 14.0f, 5.0f } },
            { MENU_SCRIPT_SET_COLOR, { }, { 0.5f, 0.5f, 0.5f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 0.5f, 2.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* cornerImage4FadeOutScript */
        {
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -0.5f, 2.0f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* risingImageSpawnScript */
        {
            { MENU_SCRIPT_CALL, { callback: createMenuRisingImage3 } },
            { MENU_SCRIPT_WAIT, { }, { 1.0f }, 1 },
            { MENU_SCRIPT_CALL, { callback: createMenuRisingImage17 } },
            { MENU_SCRIPT_WAIT, { }, { 1.0f }, 1 },
            { MENU_SCRIPT_CALL, { callback: createMenuRisingImage15 } },
            { MENU_SCRIPT_WAIT, { }, { 1.0f }, 1 },
            { MENU_SCRIPT_CALL, { callback: createMenuRisingImage5 } },
            { MENU_SCRIPT_WAIT, { }, { 1.0f }, 1 },
            { MENU_SCRIPT_CALL, { callback: createMenuRisingImage7 } },
            { MENU_SCRIPT_WAIT, { }, { 2.0f }, 1 },
            { MENU_SCRIPT_RESTART }
        },
        /* risingImageStopScript */
        {
            { MENU_SCRIPT_WAIT, { }, { 1.0f }, 1 },
            { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* risingImageFadeScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 0.5f, 0.5f, 0.5f, 0.0f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
            { MENU_SCRIPT_WAIT, { }, { 2.5f }, 1 },
            { MENU_SCRIPT_STEP_COLOR, { }, { 0.0f, 0.0f, 0.0f, -1.0f, 0.5f }, 1 },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* risingImage3Script */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 58.0f, 30.0f, 10.0f, 5.0f } },
            { MENU_SCRIPT_MOVE_BY, { }, { 0.0f, -8.0f, 8.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* risingImage17Script */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 58.0f, 30.0f, 10.0f, 5.0f } },
            { MENU_SCRIPT_MOVE_BY, { }, { 0.0f, -8.0f, 8.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* risingImage15Script */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 58.0f, 30.0f, 10.0f, 5.0f } },
            { MENU_SCRIPT_MOVE_BY, { }, { 0.0f, -8.0f, 8.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* risingImage7Script */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 55.5f, 30.0f, 15.0f, 5.0f } },
            { MENU_SCRIPT_MOVE_BY, { }, { 0.0f, -8.0f, 8.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* risingImage5Script */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 55.5f, 30.0f, 15.0f, 5.0f } },
            { MENU_SCRIPT_MOVE_BY, { }, { 0.0f, -8.0f, 8.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* normalItemPlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { -30.0f, 0.0f, 36.0f, 7.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 3.5f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* racingItemPlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 30.0f, 0.0f, 36.0f, 7.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 3.5f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* itemHighlightScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 0.5f, 0.5f, 0.3f, 0.5f } },
            { MENU_SCRIPT_STEP_COLOR, { }, { -0.175f, -0.375f, -0.375f, 0.0f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { -2 } } }
        },
        /* itemDimScript */
        {
            { MENU_SCRIPT_SET_COLOR, { }, { 0.125f, 0.125f, 0.125f, 0.5f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* variantCollapseScript */
        {
            { MENU_SCRIPT_SCALE_BY, { }, { 0.0f, -14.0f, 0.5f }, 1 },
            { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* blurGrowScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_SCALE_BY, { }, { 4.0f, 3.0f, 1.0f }, 1 },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* blurShrinkScript */
        {
            { MENU_SCRIPT_SCALE_BY, { }, { -4.0f, -3.0f, 1.0f }, 1 },
            { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
            { MENU_SCRIPT_FINISH, { }, { }, 1 }
        },
        /* automaticItemPlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { -30.0f, 0.0f, 36.0f, 7.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 3.5f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* manualItemPlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 30.0f, 0.0f, 36.0f, 7.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 3.5f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* transmissionCollapseScript */
        {
            { MENU_SCRIPT_SCALE_BY, { }, { 0.0f, -14.0f, 0.5f }, 1 },
            { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* vibrationOffItemPlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 40.0f, 0.0f, 18.0f, 7.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 3.5f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* vibrationOnItemPlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { -40.0f, 0.0f, 18.0f, 7.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 3.5f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* vibrationTitlePlaceScript */
        {
            { MENU_SCRIPT_SET_RECT, { }, { 0.0f, 0.0f, 45.0f, 5.0f } },
            { MENU_SCRIPT_SET_PARAMS, { }, { 4.0f, 0.0f, 0.0f, 0.0f } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        },
        /* vibrationCollapseScript */
        {
            { MENU_SCRIPT_SCALE_BY, { }, { 0.0f, -14.0f, 0.5f }, 1 },
            { MENU_SCRIPT_WAIT, { }, { 0.5f }, 1 },
            { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
            { MENU_SCRIPT_JUMP, { { 0 } }, { }, 1 }
        }
    },
    /* rulerMpeg */
    {
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu9RulerMpeg),
            VTABLE_ENTRY(destroyRulerMpeg),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu9RulerMpeg),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu9RulerMpeg",
        /* image1TypeName */
        "Q29gt2k_menut5Image1i1",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* displayMpegTypeName */
        "11displayMpeg",
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        }
    },
    /* rulerUnit */
    {
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu9RulerUnit),
            VTABLE_ENTRY(destroyRulerUnit),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu9RulerUnit),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu9RulerUnit",
        /* image1TypeName */
        "Q29gt2k_menut5Image1i1",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        }
    },
    /* selectColorUnit */
    {
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu15SelectColorUnit),
            VTABLE_ENTRY(destroySelectColorUnit),
            VTABLE_ENTRY(update__Q29gt2k_menu15SelectColorUnit),
            VTABLE_ENTRY(draw__Q29gt2k_menu15SelectColorUnit),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu15SelectColorUnit",
        /* rectangle1TypeName */
        "Q29gt2k_menut9Rectangle1i1",
        /* image1TypeName */
        "Q29gt2k_menut5Image1i1",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* rectangle1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut9Rectangle1i1),
            VTABLE_ENTRY(destroySingleTrackRectangle),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* image1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut5Image1i1),
            VTABLE_ENTRY(destroyImage1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        }
    },
    /* model */
    {
        /* cameraFormat */
        "(%f, %f, %f) %f %f %f\n",
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu5Model),
            VTABLE_ENTRY(destroyModel),
            VTABLE_ENTRY(update__Q29gt2k_menu5Model),
            VTABLE_ENTRY(draw__Q29gt2k_menu5Model),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu5Model",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* controlDevicePortTypeName */
        "17ControlDevicePort",
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        }
    },
    /* mpegImage */
    {
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu9MpegImage),
            VTABLE_ENTRY(destroyMpegImage),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu9MpegImage),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu9MpegImage",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* displayMpegTypeName */
        "11displayMpeg",
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        }
    },
    /* sideRuler */
    {
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu9SideRuler),
            VTABLE_ENTRY(destroySideRuler),
            VTABLE_ENTRY(update__Q29gt2k_menu9SideRuler),
            VTABLE_ENTRY(draw__Q29gt2k_menu9SideRuler),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu9SideRuler",
        /* image1TypeName */
        "Q29gt2k_menut5Image1i1",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* controlDevicePortTypeName */
        "17ControlDevicePort",
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        }
    },
    /* peakLight */
    {
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu9PeakLight),
            VTABLE_ENTRY(destroyPeakLight),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu9PeakLight),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu9PeakLight",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        }
    },
    /* cameraMan */
    {
        /* cameraFormat */
        "(%f, %f, %f) %f %f %f\n",
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu9CameraMan),
            VTABLE_ENTRY(destroyCameraMan),
            VTABLE_ENTRY(update__Q29gt2k_menu9CameraMan),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu9CameraMan",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* controlDevicePortTypeName */
        "17ControlDevicePort",
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        }
    },
    /* timer */
    {
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu5Timer),
            VTABLE_ENTRY(destroyTimer),
            VTABLE_ENTRY(update__Q29gt2k_menu5Timer),
            VTABLE_ENTRY(draw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu5Timer"
    },
    /* showroom */
    {
        /* cameraFormat */
        "(%f, %f, %f) %f %f %f\n",
        /* blurOffsets */
        {
            { -0.4375f, 0.4375f }, { -0.3125f, -0.1875f }, { -0.1875f, 0.1875f }, { -0.0625f, -0.4375f },
            { 0.0625f, -0.0625f }, { 0.1875f, 0.3125f }, { 0.3125f, -0.3125f }, { 0.4375f, 0.0625f }
        },
        /* controlDevicePortTypeName */
        "17ControlDevicePort",
        /* displayMpegTypeName */
        "11displayMpeg"
    },
    /* blur2D */
    {
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu6Blur2D),
            VTABLE_ENTRY(destroyBlur2D),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu6Blur2D),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu6Blur2D",
        /* transitive1TypeName */
        "Q29gt2k_menut10Transitive1i1",
        /* transitive1Vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menut10Transitive1i1),
            VTABLE_ENTRY(destroyTransitive1),
            VTABLE_ENTRY(updateMenuTransitive1),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* offsets */
        {
            { -0.875f, 0.875f }, { -0.625f, -0.375f }, { -0.375f, 0.375f }, { -0.125f, -0.875f },
            { 0.125f, -0.125f }, { 0.375f, 0.625f }, { 0.625f, -0.625f }, { 0.875f, 0.125f }
        }
    },
    /* drawable */
    {
        /* sampleOffsets */
        {
            { -1.5f, -1.75f }, { -1.5f, -0.75f }, { -1.5f, 0.25f }, { -1.5f, 1.25f },
            { -0.5f, -1.25f }, { -0.5f, -0.25f }, { -0.5f, 0.75f }, { -0.5f, 1.75f },
            { 0.5f, -1.75f }, { 0.5f, -0.75f }, { 0.5f, 0.25f }, { 0.5f, 1.25f },
            { 1.5f, -1.25f }, { 1.5f, -0.25f }, { 1.5f, 0.75f }, { 1.5f, 1.75f }
        },
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu8Drawable),
            VTABLE_ENTRY(destroyDrawable),
            VTABLE_ENTRY(update__Q29gt2k_menu6Object),
            VTABLE_ENTRY(draw__Q29gt2k_menu8Drawable),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* typeName */
        "Q29gt2k_menu8Drawable"
    },
    /* object */
    {
        /* rootVtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu10ObjectRoot),
            VTABLE_ENTRY(destroyObjectRoot),
            VTABLE_ENTRY(update__Q29gt2k_menu10ObjectRoot),
            VTABLE_ENTRY(draw__Q29gt2k_menu10ObjectRoot),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* vtable */
        {
            VTABLE_ENTRY(__tfQ29gt2k_menu6Object),
            VTABLE_ENTRY(destroyObject),
            VTABLE_ENTRY(update__Q29gt2k_menu6Object),
            VTABLE_ENTRY(draw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(afterDraw__Q29gt2k_menu6Object),
            VTABLE_ENTRY(onRemove__Q29gt2k_menu6Object)
        },
        /* rootTypeName */
        "Q29gt2k_menu10ObjectRoot"
    }
};

__asm__(".globl _vt$Q29gt2k_menu6TexEnd\n_vt$Q29gt2k_menu6TexEnd = g_menuConstants + 0\n");
__asm__(".globl _vt$Q29gt2k_menu8TexBegin\n_vt$Q29gt2k_menu8TexBegin = g_menuConstants + 48\n");
__asm__(".globl _vt$Q29gt2k_menut5Image1i2\n_vt$Q29gt2k_menut5Image1i2 = g_menuConstants + 96\n");
__asm__(".globl _vt$Q29gt2k_menut10Transitive1i2\n_vt$Q29gt2k_menut10Transitive1i2 = g_menuConstants + 144\n");
__asm__(".globl _vt$Q29gt2k_menut9Rectangle1i1\n_vt$Q29gt2k_menut9Rectangle1i1 = g_menuConstants + 192\n");
__asm__(".globl _vt$Q29gt2k_menut5Image1i1\n_vt$Q29gt2k_menut5Image1i1 = g_menuConstants + 240\n");
__asm__(".globl _vt$Q29gt2k_menut10Transitive1i1\n_vt$Q29gt2k_menut10Transitive1i1 = g_menuConstants + 288\n");
__asm__(".globl _vt$Q29gt2k_menu14TaikenSequence\n_vt$Q29gt2k_menu14TaikenSequence = g_menuConstants + 336\n");
__asm__(".globl g_menuTexEndTypeName\ng_menuTexEndTypeName = g_menuConstants + 384\n");
__asm__(".globl g_menuTexBeginTypeName\ng_menuTexBeginTypeName = g_menuConstants + 408\n");
__asm__(".globl g_menuImage2TypeName\ng_menuImage2TypeName = g_menuConstants + 432\n");
__asm__(".globl g_menuTransitive2TypeName\ng_menuTransitive2TypeName = g_menuConstants + 456\n");
__asm__(".globl g_menuRectangle1TypeName\ng_menuRectangle1TypeName = g_menuConstants + 488\n");
__asm__(".globl g_menuImage1TypeName\ng_menuImage1TypeName = g_menuConstants + 520\n");
__asm__(".globl g_menuTransitive1TypeName\ng_menuTransitive1TypeName = g_menuConstants + 544\n");
__asm__(".globl g_taikenSequenceTypeName\ng_taikenSequenceTypeName = g_menuConstants + 576\n");
__asm__(".globl g_menuFadeInScript\ng_menuFadeInScript = g_menuConstants + 648\n");
__asm__(".globl g_menuFadeOutScript\ng_menuFadeOutScript = g_menuConstants + 840\n");
__asm__(".globl g_menuUpperGradientScript\ng_menuUpperGradientScript = g_menuConstants + 1080\n");
__asm__(".globl g_menuLowerGradientScript\ng_menuLowerGradientScript = g_menuConstants + 1368\n");
__asm__(".globl g_menuBackdropImage0Script\ng_menuBackdropImage0Script = g_menuConstants + 1656\n");
__asm__(".globl g_menuBackdropImage10Script\ng_menuBackdropImage10Script = g_menuConstants + 1944\n");
__asm__(".globl g_menuCarFadeInScript\ng_menuCarFadeInScript = g_menuConstants + 2088\n");
__asm__(".globl g_menuReflectionFadeInScript\ng_menuReflectionFadeInScript = g_menuConstants + 2232\n");
__asm__(".globl g_menuCameraApproachScript\ng_menuCameraApproachScript = g_menuConstants + 2376\n");
__asm__(".globl g_menuCarFadeOutScript\ng_menuCarFadeOutScript = g_menuConstants + 2712\n");
__asm__(".globl g_menuReflectionFadeOutScript\ng_menuReflectionFadeOutScript = g_menuConstants + 2808\n");
__asm__(".globl g_menuCarDimScript\ng_menuCarDimScript = g_menuConstants + 2904\n");
__asm__(".globl g_menuReflectionDimScript\ng_menuReflectionDimScript = g_menuConstants + 3048\n");
__asm__(".globl g_menuCarBrightenScript\ng_menuCarBrightenScript = g_menuConstants + 3192\n");
__asm__(".globl g_menuReflectionBrightenScript\ng_menuReflectionBrightenScript = g_menuConstants + 3336\n");
__asm__(".globl g_menuSideRulerPlaceScript\ng_menuSideRulerPlaceScript = g_menuConstants + 3480\n");
__asm__(".globl g_menuSideRulerFadeOutScript\ng_menuSideRulerFadeOutScript = g_menuConstants + 3672\n");
__asm__(".globl g_menuSideRulerFadeInScript\ng_menuSideRulerFadeInScript = g_menuConstants + 3864\n");
__asm__(".globl g_menuMovieFadeInScript\ng_menuMovieFadeInScript = g_menuConstants + 4008\n");
__asm__(".globl g_menuTitleLogoFadeInScript\ng_menuTitleLogoFadeInScript = g_menuConstants + 4200\n");
__asm__(".globl g_menuPressStartFadeInScript\ng_menuPressStartFadeInScript = g_menuConstants + 4392\n");
__asm__(".globl g_menuPressStartLightScript\ng_menuPressStartLightScript = g_menuConstants + 4728\n");
__asm__(".globl g_menuTitleLogoFadeOutScript\ng_menuTitleLogoFadeOutScript = g_menuConstants + 5016\n");
__asm__(".globl g_menuPressStartCollapseScript\ng_menuPressStartCollapseScript = g_menuConstants + 5208\n");
__asm__(".globl g_menuTitleLightBurstScript\ng_menuTitleLightBurstScript = g_menuConstants + 5400\n");
__asm__(".globl g_menuColorSwatchPlaceScript\ng_menuColorSwatchPlaceScript = g_menuConstants + 5736\n");
__asm__(".globl g_menuColorNamePlaceScript\ng_menuColorNamePlaceScript = g_menuConstants + 5880\n");
__asm__(".globl g_menuColorNameCollapseScript\ng_menuColorNameCollapseScript = g_menuConstants + 6024\n");
__asm__(".globl g_menuColorNameLightScript\ng_menuColorNameLightScript = g_menuConstants + 6168\n");
__asm__(".globl g_menuColorLightBurstScript\ng_menuColorLightBurstScript = g_menuConstants + 6456\n");
__asm__(".globl g_menuCaptionSpawnScript\ng_menuCaptionSpawnScript = g_menuConstants + 6792\n");
__asm__(".globl g_menuCaptionStopScript\ng_menuCaptionStopScript = g_menuConstants + 7032\n");
__asm__(".globl g_menuCaptionImage21Script\ng_menuCaptionImage21Script = g_menuConstants + 7128\n");
__asm__(".globl g_menuCaptionImage6Script\ng_menuCaptionImage6Script = g_menuConstants + 7416\n");
__asm__(".globl g_menuCornerImage8FadeInScript\ng_menuCornerImage8FadeInScript = g_menuConstants + 7752\n");
__asm__(".globl g_menuCornerImage8FadeOutScript\ng_menuCornerImage8FadeOutScript = g_menuConstants + 7944\n");
__asm__(".globl g_menuCornerImage4FadeInScript\ng_menuCornerImage4FadeInScript = g_menuConstants + 8040\n");
__asm__(".globl g_menuCornerImage4FadeOutScript\ng_menuCornerImage4FadeOutScript = g_menuConstants + 8232\n");
__asm__(".globl g_menuRisingImageSpawnScript\ng_menuRisingImageSpawnScript = g_menuConstants + 8328\n");
__asm__(".globl g_menuRisingImageStopScript\ng_menuRisingImageStopScript = g_menuConstants + 8856\n");
__asm__(".globl g_menuRisingImageFadeScript\ng_menuRisingImageFadeScript = g_menuConstants + 9000\n");
__asm__(".globl g_menuRisingImage3Script\ng_menuRisingImage3Script = g_menuConstants + 9240\n");
__asm__(".globl g_menuRisingImage17Script\ng_menuRisingImage17Script = g_menuConstants + 9384\n");
__asm__(".globl g_menuRisingImage15Script\ng_menuRisingImage15Script = g_menuConstants + 9528\n");
__asm__(".globl g_menuRisingImage7Script\ng_menuRisingImage7Script = g_menuConstants + 9672\n");
__asm__(".globl g_menuRisingImage5Script\ng_menuRisingImage5Script = g_menuConstants + 9816\n");
__asm__(".globl g_menuNormalItemPlaceScript\ng_menuNormalItemPlaceScript = g_menuConstants + 9960\n");
__asm__(".globl g_menuRacingItemPlaceScript\ng_menuRacingItemPlaceScript = g_menuConstants + 10104\n");
__asm__(".globl g_menuItemHighlightScript\ng_menuItemHighlightScript = g_menuConstants + 10248\n");
__asm__(".globl g_menuItemDimScript\ng_menuItemDimScript = g_menuConstants + 10392\n");
__asm__(".globl g_menuVariantCollapseScript\ng_menuVariantCollapseScript = g_menuConstants + 10488\n");
__asm__(".globl g_menuBlurGrowScript\ng_menuBlurGrowScript = g_menuConstants + 10632\n");
__asm__(".globl g_menuBlurShrinkScript\ng_menuBlurShrinkScript = g_menuConstants + 10776\n");
__asm__(".globl g_menuAutomaticItemPlaceScript\ng_menuAutomaticItemPlaceScript = g_menuConstants + 10920\n");
__asm__(".globl g_menuManualItemPlaceScript\ng_menuManualItemPlaceScript = g_menuConstants + 11064\n");
__asm__(".globl g_menuTransmissionCollapseScript\ng_menuTransmissionCollapseScript = g_menuConstants + 11208\n");
__asm__(".globl g_menuVibrationOffItemPlaceScript\ng_menuVibrationOffItemPlaceScript = g_menuConstants + 11352\n");
__asm__(".globl g_menuVibrationOnItemPlaceScript\ng_menuVibrationOnItemPlaceScript = g_menuConstants + 11496\n");
__asm__(".globl g_menuVibrationTitlePlaceScript\ng_menuVibrationTitlePlaceScript = g_menuConstants + 11640\n");
__asm__(".globl g_menuVibrationCollapseScript\ng_menuVibrationCollapseScript = g_menuConstants + 11784\n");
__asm__(".globl _vt$Q29gt2k_menu9RulerMpeg\n_vt$Q29gt2k_menu9RulerMpeg = g_menuConstants + 11976\n");
__asm__(".globl g_menuRulerMpegTypeName\ng_menuRulerMpegTypeName = g_menuConstants + 12024\n");
__asm__(".globl g_rulerMpegTransitive1TypeName\ng_rulerMpegTransitive1TypeName = g_menuConstants + 12072\n");
__asm__(".globl _vt$Q29gt2k_menu9RulerUnit\n_vt$Q29gt2k_menu9RulerUnit = g_menuConstants + 12168\n");
__asm__(".globl g_menuRulerUnitTypeName\ng_menuRulerUnitTypeName = g_menuConstants + 12216\n");
__asm__(".globl g_rulerUnitImage1TypeName\ng_rulerUnitImage1TypeName = g_menuConstants + 12240\n");
__asm__(".globl g_rulerUnitTransitive1TypeName\ng_rulerUnitTransitive1TypeName = g_menuConstants + 12264\n");
__asm__(".globl _vt$Q29gt2k_menu15SelectColorUnit\n_vt$Q29gt2k_menu15SelectColorUnit = g_menuConstants + 12344\n");
__asm__(".globl g_menuSelectColorUnitTypeName\ng_menuSelectColorUnitTypeName = g_menuConstants + 12392\n");
__asm__(".globl g_selectColorUnitRectangle1TypeName\ng_selectColorUnitRectangle1TypeName = g_menuConstants + 12424\n");
__asm__(".globl g_selectColorUnitImage1TypeName\ng_selectColorUnitImage1TypeName = g_menuConstants + 12456\n");
__asm__(".globl g_selectColorUnitTransitive1TypeName\ng_selectColorUnitTransitive1TypeName = g_menuConstants + 12480\n");
__asm__(".globl _vt$Q29gt2k_menu5Model\n_vt$Q29gt2k_menu5Model = g_menuConstants + 12680\n");
__asm__(".globl g_menuModelTypeName\ng_menuModelTypeName = g_menuConstants + 12728\n");
__asm__(".globl g_menuModelTransitive1TypeName\ng_menuModelTransitive1TypeName = g_menuConstants + 12752\n");
__asm__(".globl _vt$Q29gt2k_menu9MpegImage\n_vt$Q29gt2k_menu9MpegImage = g_menuConstants + 12856\n");
__asm__(".globl g_menuMpegImageTypeName\ng_menuMpegImageTypeName = g_menuConstants + 12904\n");
__asm__(".globl g_mpegImageTransitive1TypeName\ng_mpegImageTransitive1TypeName = g_menuConstants + 12928\n");
__asm__(".globl _vt$Q29gt2k_menu9SideRuler\n_vt$Q29gt2k_menu9SideRuler = g_menuConstants + 13024\n");
__asm__(".globl g_menuSideRulerTypeName\ng_menuSideRulerTypeName = g_menuConstants + 13072\n");
__asm__(".globl g_sideRulerImage1TypeName\ng_sideRulerImage1TypeName = g_menuConstants + 13096\n");
__asm__(".globl g_sideRulerTransitive1TypeName\ng_sideRulerTransitive1TypeName = g_menuConstants + 13120\n");
__asm__(".globl _vt$Q29gt2k_menu9PeakLight\n_vt$Q29gt2k_menu9PeakLight = g_menuConstants + 13224\n");
__asm__(".globl g_menuPeakLightTypeName\ng_menuPeakLightTypeName = g_menuConstants + 13272\n");
__asm__(".globl g_peakLightTransitive1TypeName\ng_peakLightTransitive1TypeName = g_menuConstants + 13296\n");
__asm__(".globl _vt$Q29gt2k_menu9CameraMan\n_vt$Q29gt2k_menu9CameraMan = g_menuConstants + 13400\n");
__asm__(".globl g_menuCameraManTypeName\ng_menuCameraManTypeName = g_menuConstants + 13448\n");
__asm__(".globl g_cameraManTransitive1TypeName\ng_cameraManTransitive1TypeName = g_menuConstants + 13472\n");
__asm__(".globl _vt$Q29gt2k_menu5Timer\n_vt$Q29gt2k_menu5Timer = g_menuConstants + 13576\n");
__asm__(".globl g_menuTimerTypeName\ng_menuTimerTypeName = g_menuConstants + 13624\n");
__asm__(".globl g_menuShowroomBlurOffsets\ng_menuShowroomBlurOffsets = g_menuConstants + 13672\n");
__asm__(".globl _vt$Q29gt2k_menu6Blur2D\n_vt$Q29gt2k_menu6Blur2D = g_menuConstants + 13776\n");
__asm__(".globl g_menuBlur2DTypeName\ng_menuBlur2DTypeName = g_menuConstants + 13824\n");
__asm__(".globl g_blur2DTransitive1TypeName\ng_blur2DTransitive1TypeName = g_menuConstants + 13848\n");
__asm__(".globl g_menuBlurOffsets\ng_menuBlurOffsets = g_menuConstants + 13928\n");
__asm__(".globl g_menuQuadSampleOffsets\ng_menuQuadSampleOffsets = g_menuConstants + 13992\n");
__asm__(".globl _vt$Q29gt2k_menu8Drawable\n_vt$Q29gt2k_menu8Drawable = g_menuConstants + 14120\n");
__asm__(".globl g_menuDrawableTypeName\ng_menuDrawableTypeName = g_menuConstants + 14168\n");
__asm__(".globl _vt$Q29gt2k_menu10ObjectRoot\n_vt$Q29gt2k_menu10ObjectRoot = g_menuConstants + 14192\n");
__asm__(".globl _vt$Q29gt2k_menu6Object\n_vt$Q29gt2k_menu6Object = g_menuConstants + 14240\n");
__asm__(".globl g_menuObjectRootTypeName\ng_menuObjectRootTypeName = g_menuConstants + 14288\n");
