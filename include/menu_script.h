#ifndef MENU_SCRIPT_H
#define MENU_SCRIPT_H

/* The scripts that move, scale and colour the objects of the menu. A script is an array of
   commands. Times are in seconds, speeds are per second, and colours go from 0 to 1. Positions
   count from the middle of the screen to the right and down. */

/* The size of the screen in the units of the menu, and its upper left corner. */
#define MENU_WIDTH 142.857147f
#define MENU_HEIGHT 100.0f
#define MENU_LEFT (-MENU_WIDTH / 2.0f)
#define MENU_TOP (-MENU_HEIGHT / 2.0f)

#ifdef __cplusplus
namespace gt2k_menu { class Object; }
typedef gt2k_menu::Object MenuScriptObject;
#else
typedef void MenuScriptObject;
#endif

enum MenuScriptOpcode {                 /* arguments; values */
    MENU_SCRIPT_NEXT,
    MENU_SCRIPT_JUMP,                   /* distance, 0 stays at this command */
    MENU_SCRIPT_REPEAT,                 /* distance, how often */
    MENU_SCRIPT_RESTART,
    MENU_SCRIPT_WAIT,                   /* ; time */
    MENU_SCRIPT_FINISH,
    MENU_SCRIPT_SET_RECT,               /* ; x, y, width, height */
    MENU_SCRIPT_MOVE_BY,                /* ; speed x, speed y, time */
    MENU_SCRIPT_MOVE_TO,                /* ; x, y, speed */
    MENU_SCRIPT_SCALE_BY,               /* ; speed of the width, of the height, time */
    MENU_SCRIPT_SCALE_TO,               /* ; width, height, speed */
    MENU_SCRIPT_SKIP,
    MENU_SCRIPT_SET_COLOR,              /* ; red, green, blue, alpha */
    MENU_SCRIPT_SET_VERTEX_COLOR,       /* corner; red, green, blue, alpha */
    MENU_SCRIPT_STEP_COLOR,             /* ; four speeds, time */
    MENU_SCRIPT_STEP_VERTEX_COLORS,     /* two corners; four speeds, time */
    MENU_SCRIPT_FADE_TO_COLOR,          /* ; red, green, blue, alpha, time */
    MENU_SCRIPT_SET_SHRINK,             /* ; x, y */
    MENU_SCRIPT_STEP_SHRINK,            /* ; speed x, speed y, time */
    MENU_SCRIPT_SET_STEP,               /* ; x, y */
    MENU_SCRIPT_STEP_STEP,              /* ; speed x, speed y, time */
    MENU_SCRIPT_SET_PARAMS,             /* ; four values */
    MENU_SCRIPT_STEP_PARAMS,            /* ; four speeds, time */
    MENU_SCRIPT_CALL                    /* callback */
};

struct MenuScriptCommand {
    int opcode;
    union {
        int numbers[3];
        void (*callback)(MenuScriptObject *object);     /* gets the object with the script */
    } args;
    float values[7];
    int yield;                          /* the next command waits for the next frame */
};

/* The scripts of the menu, in the order in which src/data/menu_dispatch.c holds them. */
extern const struct MenuScriptCommand g_menuFadeInScript[];
extern const struct MenuScriptCommand g_menuFadeOutScript[];
extern const struct MenuScriptCommand g_menuUpperGradientScript[];
extern const struct MenuScriptCommand g_menuLowerGradientScript[];
extern const struct MenuScriptCommand g_menuBackdropImage0Script[];
extern const struct MenuScriptCommand g_menuBackdropImage10Script[];
extern const struct MenuScriptCommand g_menuCarFadeInScript[];
extern const struct MenuScriptCommand g_menuReflectionFadeInScript[];
extern const struct MenuScriptCommand g_menuCameraApproachScript[];
extern const struct MenuScriptCommand g_menuCarFadeOutScript[];
extern const struct MenuScriptCommand g_menuReflectionFadeOutScript[];
extern const struct MenuScriptCommand g_menuCarDimScript[];
extern const struct MenuScriptCommand g_menuReflectionDimScript[];
extern const struct MenuScriptCommand g_menuCarBrightenScript[];
extern const struct MenuScriptCommand g_menuReflectionBrightenScript[];
extern const struct MenuScriptCommand g_menuSideRulerPlaceScript[];
extern const struct MenuScriptCommand g_menuSideRulerFadeOutScript[];
extern const struct MenuScriptCommand g_menuSideRulerFadeInScript[];
extern const struct MenuScriptCommand g_menuMovieFadeInScript[];
extern const struct MenuScriptCommand g_menuTitleLogoFadeInScript[];
extern const struct MenuScriptCommand g_menuPressStartFadeInScript[];
extern const struct MenuScriptCommand g_menuPressStartLightScript[];
extern const struct MenuScriptCommand g_menuTitleLogoFadeOutScript[];
extern const struct MenuScriptCommand g_menuPressStartCollapseScript[];
extern const struct MenuScriptCommand g_menuTitleLightBurstScript[];
extern const struct MenuScriptCommand g_menuColorSwatchPlaceScript[];
extern const struct MenuScriptCommand g_menuColorNamePlaceScript[];
extern const struct MenuScriptCommand g_menuColorNameCollapseScript[];
extern const struct MenuScriptCommand g_menuColorNameLightScript[];
extern const struct MenuScriptCommand g_menuColorLightBurstScript[];
extern const struct MenuScriptCommand g_menuCaptionSpawnScript[];
extern const struct MenuScriptCommand g_menuCaptionStopScript[];
extern const struct MenuScriptCommand g_menuCaptionImage21Script[];
extern const struct MenuScriptCommand g_menuCaptionImage6Script[];
extern const struct MenuScriptCommand g_menuCornerImage8FadeInScript[];
extern const struct MenuScriptCommand g_menuCornerImage8FadeOutScript[];
extern const struct MenuScriptCommand g_menuCornerImage4FadeInScript[];
extern const struct MenuScriptCommand g_menuCornerImage4FadeOutScript[];
extern const struct MenuScriptCommand g_menuRisingImageSpawnScript[];
extern const struct MenuScriptCommand g_menuRisingImageStopScript[];
extern const struct MenuScriptCommand g_menuRisingImageFadeScript[];
extern const struct MenuScriptCommand g_menuRisingImage3Script[];
extern const struct MenuScriptCommand g_menuRisingImage17Script[];
extern const struct MenuScriptCommand g_menuRisingImage15Script[];
extern const struct MenuScriptCommand g_menuRisingImage7Script[];
extern const struct MenuScriptCommand g_menuRisingImage5Script[];
extern const struct MenuScriptCommand g_menuNormalItemPlaceScript[];
extern const struct MenuScriptCommand g_menuRacingItemPlaceScript[];
extern const struct MenuScriptCommand g_menuItemHighlightScript[];
extern const struct MenuScriptCommand g_menuItemDimScript[];
extern const struct MenuScriptCommand g_menuVariantCollapseScript[];
extern const struct MenuScriptCommand g_menuBlurGrowScript[];
extern const struct MenuScriptCommand g_menuBlurShrinkScript[];
extern const struct MenuScriptCommand g_menuAutomaticItemPlaceScript[];
extern const struct MenuScriptCommand g_menuManualItemPlaceScript[];
extern const struct MenuScriptCommand g_menuTransmissionCollapseScript[];
extern const struct MenuScriptCommand g_menuVibrationOffItemPlaceScript[];
extern const struct MenuScriptCommand g_menuVibrationOnItemPlaceScript[];
extern const struct MenuScriptCommand g_menuVibrationTitlePlaceScript[];
extern const struct MenuScriptCommand g_menuVibrationCollapseScript[];

#ifdef __cplusplus
extern "C" {
#endif

/* What scripts call. */
void setMenuTransitionSignalPositive(MenuScriptObject *);
void createMenuCaptionImage21(MenuScriptObject *parent);
void createMenuCaptionImage6(MenuScriptObject *parent);
void createMenuRisingImage3(MenuScriptObject *parent);
void createMenuRisingImage17(MenuScriptObject *parent);
void createMenuRisingImage15(MenuScriptObject *parent);
void createMenuRisingImage7(MenuScriptObject *parent);
void createMenuRisingImage5(MenuScriptObject *parent);

#ifdef __cplusplus
}
#endif

#endif
