#pragma implementation "taiken_sequence.h"

#include "control.h"
#include "menu_movie.h"
#include "taiken_sequence.h"
#include "app_display.h"
#include "c_library.h"
#include "game_sound.h"
#include "menu_showroom.h"
#include "menu_widgets.h"
#include "pglu.h"
#include "volume.h"
#include "vtable.h"

using namespace gt2k_menu;

EMIT_HEADER_STRINGS;

static int g_menuTransitionSignal;
static SideRuler *g_menuSideRuler;
static MpegImage *g_menuMovieImage;
static Image<1> *g_menuTitleLogo, *g_menuPressStart;
static PeakLight *g_menuPressStartLight;
static PeakLight *g_menuColorNameLight;
static Transitive<1> *g_menuCaptionSpawner;
static Image<1> *g_menuCornerLeftImage, *g_menuCornerRightImage;
static Transitive<1> *g_menuRisingImageSpawner;
static RulerUnit *g_menuNormalItem, *g_menuRacingItem;
static Blur2D *g_menuBlur;
static RulerUnit *g_menuAutomaticItem, *g_menuManualItem;
static RulerUnit *g_menuVibrationOnItem, *g_menuVibrationOffItem, *g_menuVibrationTitle;

static void setMenuTransitionSignalPositive(MenuScriptObject *);
static void createMenuCaptionImage21(MenuScriptObject *parent);
static void createMenuCaptionImage6(MenuScriptObject *parent);
static void createMenuRisingImage3(MenuScriptObject *parent);
static void createMenuRisingImage17(MenuScriptObject *parent);
static void createMenuRisingImage15(MenuScriptObject *parent);
static void createMenuRisingImage7(MenuScriptObject *parent);
static void createMenuRisingImage5(MenuScriptObject *parent);

/* MenuScriptCommand arrays are immutable tracks that screen helpers start and stop. */
static const MenuScriptCommand kMenuFadeInScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, 0.0f, MENU_WIDTH, MENU_HEIGHT } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 1.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -1.0f, 1.0f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuFadeOutScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, 0.0f, MENU_WIDTH, MENU_HEIGHT } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 2.0f, 0.5f }, 1 },
    { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuUpperGradientScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, -22.5f, 141.85715f, 55.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 2 } }, { 0.7f, 0.7f, 0.7f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 3 } }, { 0.7f, 0.7f, 0.7f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuLowerGradientScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, 21.5f, 141.85715f, 33.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.7f, 0.7f, 0.7f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.7f, 0.7f, 0.7f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 2 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 3 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuBackdropImage0Script[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, 32.0f, 65.0f, 20.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.3f, 0.3f, 0.5f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.3f, 0.3f, 0.5f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 2 } }, { 0.3f, 0.3f, 0.5f, 0.5f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 3 } }, { 0.3f, 0.3f, 0.5f, 0.5f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuBackdropImage10Script[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, 34.0f, 10.0f, 12.0f } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.5f, 0.5f, 0.5f, 0.5f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCarFadeInScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 1.0f, 1.0f, 1.0f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuReflectionFadeInScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.6f, 0.6f, 0.6f, 0.6f, 0.5f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCameraApproachScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 2.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_MOVE_TO, { { 0 } }, { 5.0f, 0.0f, 2.0f }, 1 },
    { MENU_SCRIPT_MOVE_TO, { { 0 } }, { 6.0f, 0.0f, 1.5f }, 1 },
    { MENU_SCRIPT_MOVE_TO, { { 0 } }, { 6.5f, 0.0f, 1.0f }, 1 },
    { MENU_SCRIPT_MOVE_TO, { { 0 } }, { 6.75f, 0.0f, 0.75f }, 1 },
    { MENU_SCRIPT_MOVE_TO, { { 0 } }, { 7.0f, 0.0f, 0.5f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCarFadeOutScript[] = {
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -1.0f, 1.0f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuReflectionFadeOutScript[] = {
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { -0.3f, -0.3f, -0.3f, -0.3f, 1.0f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCarDimScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 1.0f, 1.0f, 1.0f, 1.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -0.3f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuReflectionDimScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.3f, 0.3f, 0.3f, 0.3f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { -0.15f, -0.15f, -0.15f, -0.15f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCarBrightenScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 1.0f, 1.0f, 1.0f, 0.7f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.3f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuReflectionBrightenScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.15f, 0.15f, 0.15f, 0.15f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.15f, 0.15f, 0.15f, 0.15f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuSideRulerPlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -66.42857f, 0.0f, 10.0f, 100.0f } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 1.0f, 1.0f, 1.0f, 0.5f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 14.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuSideRulerFadeOutScript[] = {
    { MENU_SCRIPT_WAIT, { { 0 } }, { 1.0f }, 1 },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 1.0f, 1.0f, 1.0f, 0.5f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -0.5f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuSideRulerFadeInScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 1.0f, 1.0f, 1.0f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.5f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuMovieFadeInScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, -25.0f, MENU_WIDTH, 50.0f } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.71f, 0.44f, 0.324f, 0.0f } },
    { MENU_SCRIPT_STEP_VERTEX_COLORS, { { 0, 1 } }, { 0.0f, 0.0f, 0.0f, 0.5f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuTitleLogoFadeInScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, -18.0f, 74.0f, 40.0f } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.5f, 0.5f, 0.5f, 0.8f, 0.5f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuPressStartFadeInScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, 17.0f, 24.0f, 3.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.25f, 0.25f, 0.25f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.25f, 0.25f, 0.25f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 2 } }, { 0.5f, 0.5f, 0.5f, 0.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 3 } }, { 0.5f, 0.5f, 0.5f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuPressStartLightScript[] = {
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.8f, 1.0f, 1.0f, 1.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 4.0f, 4.0f, 2.0f, 0.0f } },
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -15.0f, 17.0f, 2.5f, 0.0f } },
    { MENU_SCRIPT_MOVE_TO, { { 0 } }, { 15.0f, 17.0f, 20.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { -2 } } }
};

static const MenuScriptCommand kMenuTitleLogoFadeOutScript[] = {
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -0.25f, 0.5f }, 1 },
    { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -0.25f, 0.5f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuPressStartCollapseScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 1.0f, 1.0f, 1.0f, 1.0f } },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 0.25f }, 1 },
    { MENU_SCRIPT_SCALE_TO, { { 0 } }, { 24.0f, 0.0f, 8.0f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuTitleLightBurstScript[] = {
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.4f, 0.5f, 0.5f, 1.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 4.0f, 4.0f, 1.0f, 0.0f } },
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -11.0f, 17.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SCALE_TO, { { 0 } }, { 2.5f, 0.0f, 20.0f }, 1 },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { -1.6f, -2.0f, -2.0f, -2.0f, 0.5f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuColorSwatchPlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -55.0f, 0.0f, 6.0f, 6.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 10.142857f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuColorNamePlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -40.0f, 0.0f, 40.0f, 3.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 30.071426f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuColorNameCollapseScript[] = {
    { MENU_SCRIPT_SCALE_TO, { { 0 } }, { 40.0f, 0.0f, 10.0f }, 1 },
    { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuColorNameLightScript[] = {
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.8f, 1.0f, 1.0f, 1.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 4.0f, 4.0f, 2.0f, 0.0f } },
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -60.0f, 30.071426f, 2.5f, 0.0f } },
    { MENU_SCRIPT_MOVE_TO, { { 0 } }, { -20.0f, 30.071426f, 20.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { -2 } } }
};

static const MenuScriptCommand kMenuColorLightBurstScript[] = {
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 0 } }, { 0.4f, 0.5f, 0.5f, 1.0f } },
    { MENU_SCRIPT_SET_VERTEX_COLOR, { { 1 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 4.0f, 4.0f, 1.0f, 0.0f } },
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -60.0f, 30.071426f, 2.5f, 0.0f } },
    { MENU_SCRIPT_SCALE_TO, { { 0 } }, { 2.5f, 0.0f, 20.0f }, 1 },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { -1.6f, -2.0f, -2.0f, -2.0f, 0.5f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCaptionSpawnScript[] = {
    { MENU_SCRIPT_CALL, { callback: createMenuCaptionImage21 } },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 3.0f }, 1 },
    { MENU_SCRIPT_CALL, { callback: createMenuCaptionImage6 } },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 3.0f }, 1 },
    { MENU_SCRIPT_RESTART }
};

static const MenuScriptCommand kMenuCaptionStopScript[] = {
    { MENU_SCRIPT_WAIT, { { 0 } }, { 3.0f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCaptionImage21Script[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 30.0f, -25.0f, 50.0f, 15.0f } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.5f, 0.5f, 0.5f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 2.0f }, 1 },
    { MENU_SCRIPT_SCALE_BY, { { 0 } }, { 0.0f, -30.0f, 0.5f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCaptionImage6Script[] = {
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 0.1f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 30.0f, -25.0f, 50.0f, 0.0f } },
    { MENU_SCRIPT_SCALE_BY, { { 0 } }, { 0.0f, 32.0f, 0.25f }, 1 },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 2.25f }, 1 },
    { MENU_SCRIPT_STEP_STEP, { { 0 } }, { 6.0f, 2.0f, 0.5f }, 1 },
    { MENU_SCRIPT_STEP_PARAMS, { { 0 } }, { -0.2f, 0.0f, 0.0f, 0.0f, 0.5f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCornerImage8FadeInScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 41.0f, 35.0f, 12.0f, 12.0f } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.5f, 0.5f, 0.5f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.5f, 2.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCornerImage8FadeOutScript[] = {
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -0.5f, 2.0f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCornerImage4FadeInScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 55.0f, 35.0f, 14.0f, 5.0f } },
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.5f, 0.5f, 0.5f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.5f, 2.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuCornerImage4FadeOutScript[] = {
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -0.5f, 2.0f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuRisingImageSpawnScript[] = {
    { MENU_SCRIPT_CALL, { callback: createMenuRisingImage3 } },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 1.0f }, 1 },
    { MENU_SCRIPT_CALL, { callback: createMenuRisingImage17 } },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 1.0f }, 1 },
    { MENU_SCRIPT_CALL, { callback: createMenuRisingImage15 } },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 1.0f }, 1 },
    { MENU_SCRIPT_CALL, { callback: createMenuRisingImage5 } },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 1.0f }, 1 },
    { MENU_SCRIPT_CALL, { callback: createMenuRisingImage7 } },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 2.0f }, 1 },
    { MENU_SCRIPT_RESTART }
};

static const MenuScriptCommand kMenuRisingImageStopScript[] = {
    { MENU_SCRIPT_WAIT, { { 0 } }, { 1.0f }, 1 },
    { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuRisingImageFadeScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.5f, 0.5f, 0.5f, 0.0f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f }, 1 },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 2.5f }, 1 },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { 0.0f, 0.0f, 0.0f, -1.0f, 0.5f }, 1 },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuRisingImage3Script[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 58.0f, 30.0f, 10.0f, 5.0f } },
    { MENU_SCRIPT_MOVE_BY, { { 0 } }, { 0.0f, -8.0f, 8.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuRisingImage17Script[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 58.0f, 30.0f, 10.0f, 5.0f } },
    { MENU_SCRIPT_MOVE_BY, { { 0 } }, { 0.0f, -8.0f, 8.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuRisingImage15Script[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 58.0f, 30.0f, 10.0f, 5.0f } },
    { MENU_SCRIPT_MOVE_BY, { { 0 } }, { 0.0f, -8.0f, 8.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuRisingImage7Script[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 55.5f, 30.0f, 15.0f, 5.0f } },
    { MENU_SCRIPT_MOVE_BY, { { 0 } }, { 0.0f, -8.0f, 8.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuRisingImage5Script[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 55.5f, 30.0f, 15.0f, 5.0f } },
    { MENU_SCRIPT_MOVE_BY, { { 0 } }, { 0.0f, -8.0f, 8.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuNormalItemPlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -30.0f, 0.0f, 36.0f, 7.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 3.5f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuRacingItemPlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 30.0f, 0.0f, 36.0f, 7.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 3.5f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuItemHighlightScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.5f, 0.5f, 0.3f, 0.5f } },
    { MENU_SCRIPT_STEP_COLOR, { { 0 } }, { -0.175f, -0.375f, -0.375f, 0.0f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { -2 } } }
};

static const MenuScriptCommand kMenuItemDimScript[] = {
    { MENU_SCRIPT_SET_COLOR, { { 0 } }, { 0.125f, 0.125f, 0.125f, 0.5f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuVariantCollapseScript[] = {
    { MENU_SCRIPT_SCALE_BY, { { 0 } }, { 0.0f, -14.0f, 0.5f }, 1 },
    { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuBlurGrowScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_SCALE_BY, { { 0 } }, { 4.0f, 3.0f, 1.0f }, 1 },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuBlurShrinkScript[] = {
    { MENU_SCRIPT_SCALE_BY, { { 0 } }, { -4.0f, -3.0f, 1.0f }, 1 },
    { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
    { MENU_SCRIPT_FINISH, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuAutomaticItemPlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -30.0f, 0.0f, 36.0f, 7.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 3.5f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuManualItemPlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 30.0f, 0.0f, 36.0f, 7.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 3.5f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuTransmissionCollapseScript[] = {
    { MENU_SCRIPT_SCALE_BY, { { 0 } }, { 0.0f, -14.0f, 0.5f }, 1 },
    { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuVibrationOffItemPlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 40.0f, 0.0f, 18.0f, 7.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 3.5f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuVibrationOnItemPlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { -40.0f, 0.0f, 18.0f, 7.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 3.5f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuVibrationTitlePlaceScript[] = {
    { MENU_SCRIPT_SET_RECT, { { 0 } }, { 0.0f, 0.0f, 45.0f, 5.0f } },
    { MENU_SCRIPT_SET_PARAMS, { { 0 } }, { 4.0f, 0.0f, 0.0f, 0.0f } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

static const MenuScriptCommand kMenuVibrationCollapseScript[] = {
    { MENU_SCRIPT_SCALE_BY, { { 0 } }, { 0.0f, -14.0f, 0.5f }, 1 },
    { MENU_SCRIPT_WAIT, { { 0 } }, { 0.5f }, 1 },
    { MENU_SCRIPT_CALL, { callback: setMenuTransitionSignalPositive } },
    { MENU_SCRIPT_JUMP, { { 0 } }, { 0 }, 1 }
};

/* The animations report their end with this signal. */

extern "C" void clearMenuTransitionSignal()
{
    g_menuTransitionSignal = 0;
}

TexFile *g_menuTextureFile = 0;
static Model *g_menuCarModel = 0, *g_menuCarReflection = 0;
static SelectColorUnit *g_menuWhiteUnit = 0, *g_menuSilverUnit = 0, *g_menuBlackUnit = 0;
static SelectColorUnit *g_menuRedUnit = 0, *g_menuYellowUnit = 0;

static void setMenuTransitionSignalNegative()
{
    g_menuTransitionSignal = -1;
}

static void setMenuTransitionSignalPositive(MenuScriptObject *)
{
    g_menuTransitionSignal = 1;
}

/* Returns false once a one-shot animation completion signal has been consumed. */
static int pollMenuTransitionPending()
{
    if (g_menuTransitionSignal) {
        g_menuTransitionSignal = 0;
        return 0;
    }
    return 1;
}

static void applyMenuImageRenderState(Drawable *)
{
    pglDisable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
}

static void applyMenuBackdropGradientRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ADD_FIXED, 1.0f);
}

static void applyMenuFadeRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
}

static void createMenuFadeIn(Object *parent)
{
    Rectangle<1> *fade = new Rectangle<1>(parent);
    fade->start(kMenuFadeInScript);
    fade->drawCallback = applyMenuFadeRenderState;
}

static void createMenuFadeOut(Object *parent)
{
    Rectangle<1> *fade = new Rectangle<1>(parent);
    fade->start(kMenuFadeOutScript);
    fade->drawCallback = applyMenuFadeRenderState;
}

static void applyMenuBackdropImageRenderState(Drawable *)
{
    pglDisable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pglColorMask(1, 1, 1, 0);
}

static void createMenuBackdropGradients(Object *parent)
{
    Rectangle<1> *upper = new Rectangle<1>(parent);
    upper->start(kMenuUpperGradientScript);
    upper->stop();
    upper->drawCallback = applyMenuBackdropGradientRenderState;

    Rectangle<1> *lower = new Rectangle<1>(parent);
    lower->start(kMenuLowerGradientScript);
    lower->stop();
    lower->drawCallback = applyMenuBackdropGradientRenderState;
}

static void createMenuBackdropImages(Object *parent)
{
    Image<1> *first = new Image<1>(g_menuTextureFile, 0, parent);
    first->start(kMenuBackdropImage0Script);
    first->stop();
    first->drawCallback = applyMenuBackdropImageRenderState;

    Image<1> *second = new Image<1>(g_menuTextureFile, 10, parent);
    second->start(kMenuBackdropImage10Script);
    second->stop();
    second->drawCallback = applyMenuImageRenderState;
}

static void createMenuCarModel(Object *parent)
{
    g_menuCarModel = new Model(0, parent);
    g_menuCarModel->start(kMenuCarFadeInScript);
    g_menuCarModel->params[2] = 0.0f;
}

static void createMenuCarReflection(Object *parent)
{
    CameraMan *cameraMan = new CameraMan(parent);
    cameraMan->start(kMenuCameraApproachScript);
    cameraMan->setCameraAngles();

    g_menuCarReflection = new Model(0, parent);
    g_menuCarReflection->start(kMenuReflectionFadeInScript);
    g_menuCarReflection->params[0] = 6.0f;
    g_menuCarReflection->params[1] = 6.0f;
    g_menuCarReflection->params[2] = 1.0f;
}

static void fadeOutMenuCar()
{
    g_menuCarModel->start(kMenuCarFadeOutScript);
    g_menuCarReflection->start(kMenuReflectionFadeOutScript);
}

static void brightenMenuCar()
{
    g_menuCarModel->start(kMenuCarBrightenScript);
    g_menuCarReflection->start(kMenuReflectionBrightenScript);
}

static void dimMenuCar()
{
    g_menuCarModel->start(kMenuCarDimScript);
    g_menuCarReflection->start(kMenuReflectionDimScript);
}

static void createMenuSideRuler(Object *parent)
{
    g_menuSideRuler = new SideRuler(g_menuTextureFile, 16, parent);
    g_menuSideRuler->start(kMenuSideRulerPlaceScript);
    g_menuSideRuler->stop();
    g_menuSideRuler->drawCallback = applyMenuImageRenderState;
}

static void createMenuMovieImage(Object *parent)
{
    g_menuMovieImage = new MpegImage(parent);
    g_menuMovieImage->start(kMenuMovieFadeInScript);
    g_menuMovieImage->drawCallback = applyMenuImageRenderState;
}

static void applyMenuPressStartRenderState(Drawable *)
{
    pglDisable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pglColorMask(1, 1, 1, 1);
}

static void applyMenuLightRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ADD_ALPHA, 1.0f);
}

static void createMenuTitle(Object *parent)
{
    g_menuSideRuler->row = 0;

    g_menuTitleLogo = new Image<1>(g_menuTextureFile, 13, parent);
    g_menuTitleLogo->start(kMenuTitleLogoFadeInScript);
    g_menuTitleLogo->drawCallback = applyMenuImageRenderState;

    g_menuPressStart = new Image<1>(g_menuTextureFile, 9, parent);
    g_menuPressStart->start(kMenuPressStartFadeInScript);
    g_menuPressStart->drawCallback = applyMenuPressStartRenderState;

    g_menuPressStartLight = new PeakLight(g_menuPressStart);
    g_menuPressStartLight->start(kMenuPressStartLightScript);
    g_menuPressStartLight->drawCallback = applyMenuLightRenderState;
}

static void applyMenuLightBurstRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ADD_FIXED, 1.0f);
}

static void leaveMenuTitle(Object *parent)
{
    g_menuTitleLogo->start(kMenuTitleLogoFadeOutScript);
    g_menuPressStartLight->finish();
    g_menuPressStart->start(kMenuPressStartCollapseScript);

    for (int i = 0; i < 15; ++i) {
        PeakLight *light = new PeakLight(parent);
        light->start(kMenuTitleLightBurstScript);
        light->drawCallback = applyMenuLightBurstRenderState;
        light->x += i * 1.486f;
    }
}

/* What rolls with the ruler shows only at the place of the selected row: the callbacks below
   clip to a rectangle around it. */

static inline int toPixelsX(float x)
{
    return (int)(g_menuRenderState.current->width / MENU_WIDTH * x);
}

static inline int toPixelsY(float y)
{
    return (int)(g_menuRenderState.current->height / MENU_HEIGHT * y);
}

static void applyMenuColorSwatchRenderState(Drawable *)
{
    pglDisable(PGL_BLEND);

    int x = toPixelsX(16.4285736f);
    int y = toPixelsY(60.1428566f);
    int width = toPixelsX(7.0f);
    int height = toPixelsY(7.0f);
    pglScissor(x - width / 2, y - height / 2, width, height);
}

static void applyMenuColorNameRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);

    float w = 40.0f;
    float h = 6.0f;
    int x = toPixelsX(31.428574f);
    int y = toPixelsY(81.071426f);
    int width = toPixelsX(w);
    int height = toPixelsY(h);
    pglScissor(x - width / 2, y - height / 2, width, height);
    pglColorMask(1, 1, 1, 1);
}

static void createMenuColorUnits(Object *parent)
{
    g_menuWhiteUnit = new SelectColorUnit(g_menuTextureFile, 11, g_menuSideRuler, 10, parent);
    g_menuWhiteUnit->setDrawCallbacks(applyMenuColorSwatchRenderState,
                                      applyMenuColorNameRenderState);
    g_menuWhiteUnit->setSwatchGradient(1.0f, 1.0f, 1.0f,
        1.0f * 0.625f, 1.0f * 0.625f, 1.0f * 0.625f);

    g_menuSilverUnit = new SelectColorUnit(g_menuTextureFile, 22, g_menuSideRuler, 11, parent);
    g_menuSilverUnit->setDrawCallbacks(applyMenuColorSwatchRenderState,
                                       applyMenuColorNameRenderState);
    g_menuSilverUnit->setSwatchGradient(171.0 / 255.0, 206.0 / 255.0, 186.0 / 255.0,
        171.0 / 255.0 * 0.625, 206.0 / 255.0 * 0.625, 186.0 / 255.0 * 0.625);

    g_menuBlackUnit = new SelectColorUnit(g_menuTextureFile, 20, g_menuSideRuler, 12, parent);
    g_menuBlackUnit->setDrawCallbacks(applyMenuColorSwatchRenderState,
                                      applyMenuColorNameRenderState);
    g_menuBlackUnit->setSwatchGradient(31.0f / 255.0f, 31.0f / 255.0f, 31.0f / 255.0f,
        31.0f / 255.0f * 0.625f, 31.0f / 255.0f * 0.625f, 31.0f / 255.0f * 0.625f);

    g_menuRedUnit = new SelectColorUnit(g_menuTextureFile, 18, g_menuSideRuler, 13, parent);
    g_menuRedUnit->setDrawCallbacks(applyMenuColorSwatchRenderState,
                                    applyMenuColorNameRenderState);
    g_menuRedUnit->setSwatchGradient(1.0f, 0.0f, 0.0f,
        1.0f * 0.625f, 0.0f * 0.625f, 0.0f * 0.625f);

    g_menuYellowUnit = new SelectColorUnit(g_menuTextureFile, 19, g_menuSideRuler, 14, parent);
    g_menuYellowUnit->setDrawCallbacks(applyMenuColorSwatchRenderState,
                                       applyMenuColorNameRenderState);
    g_menuYellowUnit->setSwatchGradient(1.0f, 222.0f / 255.0f, 7.0f / 255.0f,
        1.0f * 0.625f, 222.0f / 255.0f * 0.625f, 7.0f / 255.0f * 0.625f);
}

static void resetMenuColorUnits()
{
    g_menuWhiteUnit->start(kMenuColorSwatchPlaceScript, kMenuColorNamePlaceScript);
    g_menuSilverUnit->start(kMenuColorSwatchPlaceScript, kMenuColorNamePlaceScript);
    g_menuBlackUnit->start(kMenuColorSwatchPlaceScript, kMenuColorNamePlaceScript);
    g_menuRedUnit->start(kMenuColorSwatchPlaceScript, kMenuColorNamePlaceScript);
    g_menuYellowUnit->start(kMenuColorSwatchPlaceScript, kMenuColorNamePlaceScript);

    g_menuWhiteUnit->stop();
    g_menuSilverUnit->stop();
    g_menuBlackUnit->stop();
    g_menuRedUnit->stop();
    g_menuYellowUnit->stop();
}

static void collapseMenuColorNames()
{
    g_menuWhiteUnit->startName(kMenuColorNameCollapseScript);
    g_menuSilverUnit->startName(kMenuColorNameCollapseScript);
    g_menuBlackUnit->startName(kMenuColorNameCollapseScript);
    g_menuRedUnit->startName(kMenuColorNameCollapseScript);
    g_menuYellowUnit->startName(kMenuColorNameCollapseScript);
}

static void createMenuColorNameLight(Object *parent)
{
    g_menuColorNameLight = new PeakLight(parent);
    g_menuColorNameLight->drawCallback = applyMenuLightRenderState;
    g_menuColorNameLight->start(kMenuColorNameLightScript);
}

/* Two captions that take turns run through the picture. */
static void createMenuCaptionSpawner(Object *parent)
{
    g_menuCaptionSpawner = new Transitive<1>(parent);
    g_menuCaptionSpawner->start(kMenuCaptionSpawnScript);
}

static void createMenuCaptionImage21(MenuScriptObject *parent)
{
    Image<1> *caption = new Image<1>(g_menuTextureFile, 21, parent);
    caption->start(kMenuCaptionImage21Script);
    caption->drawCallback = applyMenuImageRenderState;
}

static void createMenuCaptionImage6(MenuScriptObject *parent)
{
    Image<1> *caption = new Image<1>(g_menuTextureFile, 6, parent);
    caption->start(kMenuCaptionImage6Script);
    caption->drawCallback = applyMenuImageRenderState;
}

static void createMenuCornerImages(Object *parent)
{
    g_menuCornerLeftImage = new Image<1>(g_menuTextureFile, 8, parent);
    g_menuCornerLeftImage->start(kMenuCornerImage8FadeInScript);
    g_menuCornerLeftImage->drawCallback = applyMenuImageRenderState;

    g_menuCornerRightImage = new Image<1>(g_menuTextureFile, 4, parent);
    g_menuCornerRightImage->start(kMenuCornerImage4FadeInScript);
    g_menuCornerRightImage->drawCallback = applyMenuImageRenderState;
}

/* Five images rise one after the other, over and over. */
static void createMenuRisingImageSpawner(Object *parent)
{
    g_menuRisingImageSpawner = new Transitive<1>(parent);
    g_menuRisingImageSpawner->start(kMenuRisingImageSpawnScript);
}

static void createMenuRisingImage3(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 3, parent);
    image->start(kMenuRisingImage3Script, 0);
    image->start(kMenuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

static void createMenuRisingImage17(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 17, parent);
    image->start(kMenuRisingImage17Script, 0);
    image->start(kMenuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

static void createMenuRisingImage15(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 15, parent);
    image->start(kMenuRisingImage15Script, 0);
    image->start(kMenuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

static void createMenuRisingImage7(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 7, parent);
    image->start(kMenuRisingImage7Script, 0);
    image->start(kMenuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

static void createMenuRisingImage5(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 5, parent);
    image->start(kMenuRisingImage5Script, 0);
    image->start(kMenuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

static void confirmMenuColor(Object *parent)
{
    collapseMenuColorNames();
    g_menuColorNameLight->finish();

    for (int i = 0; i < 27; ++i) {
        PeakLight *light = new PeakLight(parent);
        light->start(kMenuColorLightBurstScript);
        light->drawCallback = applyMenuLightBurstRenderState;
        light->x += i * 1.5f;
    }
}

static void leaveMenuColorSelect(Object *)
{
    g_menuSideRuler->row = 0;
    g_menuCaptionSpawner->start(kMenuCaptionStopScript);
    g_menuRisingImageSpawner->start(kMenuRisingImageStopScript);
    g_menuCornerLeftImage->start(kMenuCornerImage8FadeOutScript);
    g_menuCornerRightImage->start(kMenuCornerImage4FadeOutScript);
    g_menuColorNameLight->finish();
}

static void applyMenuItemRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);

    float w = MENU_WIDTH;
    float h = 18.0f;
    int x = toPixelsX(MENU_WIDTH / 2.0f);
    int y = toPixelsY(53.5f);
    int width = toPixelsX(w);
    int height = toPixelsY(h);
    pglScissor(x - width / 2, y - height / 2, width, height);
}

static void createMenuVariantItems(Object *parent)
{
    g_menuNormalItem = new RulerUnit(g_menuTextureFile, 14, g_menuSideRuler, 20, parent);
    g_menuNormalItem->drawCallback = applyMenuItemRenderState;
    g_menuNormalItem->stop();

    g_menuRacingItem = new RulerUnit(g_menuTextureFile, 1, g_menuSideRuler, 20, parent);
    g_menuRacingItem->drawCallback = applyMenuItemRenderState;
    g_menuRacingItem->stop();
}

static void highlightMenuNormalItem()
{
    g_menuNormalItem->start(kMenuItemHighlightScript);
    g_menuRacingItem->start(kMenuItemDimScript);
    g_menuRacingItem->stop();
}

static void highlightMenuRacingItem()
{
    g_menuRacingItem->start(kMenuItemHighlightScript);
    g_menuNormalItem->start(kMenuItemDimScript);
    g_menuNormalItem->stop();
}

static void resetMenuVariantItems()
{
    g_menuNormalItem->start(kMenuNormalItemPlaceScript);
    g_menuRacingItem->start(kMenuRacingItemPlaceScript);
    g_menuNormalItem->stop();
    g_menuRacingItem->stop();
}

/* From the second screen on, the picture behind the choices is blurred and dark. */
static void startMenuBlur(Object *parent)
{
    g_menuBlur = new Blur2D(parent);
    g_menuBlur->start(kMenuBlurGrowScript);
    g_menuSideRuler->start(kMenuSideRulerFadeOutScript);
    dimMenuCar();
}

static void collapseOtherMenuVariant(Object *, int racing)
{
    if (racing) {
        g_menuNormalItem->start(kMenuVariantCollapseScript);
        g_menuRacingItem->stop();
    } else {
        g_menuNormalItem->stop();
        g_menuRacingItem->start(kMenuVariantCollapseScript);
    }
}

static void endMenuBlur()
{
    g_menuBlur->start(kMenuBlurShrinkScript);
    g_menuSideRuler->start(kMenuSideRulerFadeInScript);
    resetMenuColorUnits();
    brightenMenuCar();
}

static void createMenuTransmissionItems(Object *parent)
{
    g_menuAutomaticItem = new RulerUnit(g_menuTextureFile, 12, g_menuSideRuler, 25, parent);
    g_menuAutomaticItem->drawCallback = applyMenuItemRenderState;
    g_menuAutomaticItem->stop();

    g_menuManualItem = new RulerUnit(g_menuTextureFile, 2, g_menuSideRuler, 25, parent);
    g_menuManualItem->drawCallback = applyMenuItemRenderState;
    g_menuManualItem->stop();
}

static void highlightMenuAutomaticItem()
{
    g_menuAutomaticItem->start(kMenuItemHighlightScript);
    g_menuManualItem->start(kMenuItemDimScript);
    g_menuManualItem->stop();
}

static void highlightMenuManualItem()
{
    g_menuManualItem->start(kMenuItemHighlightScript);
    g_menuAutomaticItem->start(kMenuItemDimScript);
    g_menuAutomaticItem->stop();
}

static void resetMenuTransmissionItems()
{
    g_menuAutomaticItem->start(kMenuAutomaticItemPlaceScript);
    g_menuManualItem->start(kMenuManualItemPlaceScript);
    g_menuAutomaticItem->stop();
    g_menuManualItem->stop();
}

static void collapseOtherMenuTransmission(Object *, int manual)
{
    if (manual) {
        g_menuAutomaticItem->start(kMenuTransmissionCollapseScript);
        g_menuManualItem->stop();
    } else {
        g_menuAutomaticItem->stop();
        g_menuManualItem->start(kMenuTransmissionCollapseScript);
    }
}

static void returnToMenuVariantSelect(Object *parent)
{
    resetMenuVariantItems();
    new Timer(parent, setMenuTransitionSignalPositive, 0.5f);
}

static void createMenuVibrationItems(Object *parent)
{
    g_menuVibrationOnItem = new RulerUnit(g_menuTextureFile, 23, g_menuSideRuler, 30, parent);
    g_menuVibrationOnItem->drawCallback = applyMenuItemRenderState;
    g_menuVibrationOnItem->stop();

    g_menuVibrationOffItem = new RulerUnit(g_menuTextureFile, 24, g_menuSideRuler, 30, parent);
    g_menuVibrationOffItem->drawCallback = applyMenuItemRenderState;
    g_menuVibrationOffItem->stop();

    g_menuVibrationTitle = new RulerUnit(g_menuTextureFile, 25, g_menuSideRuler, 30, parent);
    g_menuVibrationTitle->drawCallback = applyMenuItemRenderState;
    g_menuVibrationTitle->stop();
}

static void highlightMenuVibrationOnItem()
{
    g_menuVibrationOnItem->start(kMenuItemHighlightScript);
    g_menuVibrationOffItem->start(kMenuItemDimScript);
    g_menuVibrationOffItem->stop();
}

static void highlightMenuVibrationOffItem()
{
    g_menuVibrationOffItem->start(kMenuItemHighlightScript);
    g_menuVibrationOnItem->start(kMenuItemDimScript);
    g_menuVibrationOnItem->stop();
}

static void resetMenuVibrationItems()
{
    g_menuVibrationOnItem->start(kMenuVibrationOnItemPlaceScript);
    g_menuVibrationOffItem->start(kMenuVibrationOffItemPlaceScript);
    g_menuVibrationTitle->start(kMenuVibrationTitlePlaceScript);
    g_menuVibrationOnItem->stop();
    g_menuVibrationOffItem->stop();
    g_menuVibrationTitle->stop();
}

static void collapseOtherMenuVibration(Object *, int vibration)
{
    if (vibration) {
        g_menuVibrationOnItem->stop();
        g_menuVibrationOffItem->start(kMenuVibrationCollapseScript);
    } else {
        g_menuVibrationOnItem->start(kMenuVibrationCollapseScript);
        g_menuVibrationOffItem->stop();
    }
}

static void returnToMenuTransmissionSelect(Object *parent)
{
    resetMenuTransmissionItems();
    new Timer(parent, setMenuTransitionSignalPositive, 0.5f);
}

namespace gt2k_menu {
/* Uploads the menu texture file to GS memory at the start of the frame and releases it at the end. */
class TexBegin : public Object {
public:
    TexBegin(Object *parent) : Object(parent) { }
    virtual void draw()
    {
        MenuRenderState *state = &g_menuRenderState;
        TexFile *texture = g_menuTextureFile;
        if (!texture) {
            state->textureAddress = -1;
            return;
        }
        state->textureAddress = g_appDisplay.allocateTextureMemory(texture->blockCount << 6, 0);
        pgluRemapTextures(texture, state->textureAddress);
        pgluAppendTextureUpload(texture->images);
        pglRequestTextureFlush();
    }
};

class TexEnd : public Object {
public:
    TexEnd(Object *parent) : Object(parent) { }
    virtual void draw()
    {
        if (g_menuRenderState.textureAddress >= 0) {
            g_appDisplay.freeTextureMemory(g_menuRenderState.textureAddress);
            g_menuRenderState.textureAddress = -1;
        }
    }
};
}

enum {
    CONFIRM_BUTTONS = BUTTON_START | BUTTON_CIRCLE | BUTTON_CROSS,
    CANCEL_BUTTONS = BUTTON_TRIANGLE | BUTTON_SQUARE,
    SHOULDER_BUTTONS = BUTTON_L1 | BUTTON_L2 | BUTTON_R1 | BUTTON_R2
};

/* Create the persistent layer tree; screen handlers only change its active tracks. */
void TaikenSequence::initialize()
{
    for (int i = 0; i < LAYER_COUNT; ++i)
        layers[i] = new Object(this);

    createMenuFadeIn(layers[FADE_LAYER]);
    createMenuBackdropGradients(layers[GRADIENT_LAYER]);
    new TexBegin(layers[IMAGE_LAYER]);
    createMenuBackdropImages(layers[IMAGE_LAYER]);
    createMenuSideRuler(layers[RULER_LAYER]);
    createMenuColorUnits(layers[RULER_LAYER]);
    createMenuVariantItems(layers[ITEM_LAYER]);
    createMenuTransmissionItems(layers[ITEM_LAYER]);
    createMenuVibrationItems(layers[ITEM_LAYER]);
    new TexEnd(layers[FADE_LAYER]);
    createMenuMovieImage(layers[MOVIE_LAYER]);
    resetMenuColorUnits();
    resetMenuVariantItems();
    resetMenuTransmissionItems();
    resetMenuVibrationItems();

    choices[COLOR].setRange(0, 5);
    choices[COLOR].setIndex(settings->color);
    choices[VARIANT].setRange(0, 2);
    choices[VARIANT].setIndex(settings->variant);
    choices[TRANSMISSION].setRange(0, 2);
    choices[TRANSMISSION].setIndex(settings->transmission);
    choices[VIBRATION].setRange(0, 2);
    choices[VIBRATION].setIndex(settings->vibration);

    choices[COLOR].setMode(MenuRange::CLAMP);
    choices[VARIANT].setMode(MenuRange::CLAMP);
    choices[TRANSMISSION].setMode(MenuRange::CLAMP);
    choices[VIBRATION].setMode(MenuRange::CLAMP);
    setScreen(TITLE);
}

void TaikenSequence::updateTitle()
{
    switch (phase) {
    case 0:
        createMenuTitle(layers[IMAGE_LAYER]);
        countdown = 900;            /* 15 seconds */
        ++phase;
        /* fall through */
    case 1:
        if (getPressedButtons(CONFIRM_BUTTONS)) {
            playMenuSound(MENU_SOUND_START);
            leaveMenuTitle(layers[IMAGE_LAYER]);
            createMenuCarModel(layers[CAR_LAYER]);
            createMenuCarReflection(layers[REFLECTION_LAYER]);
            nextScreen = COLOR_SELECT;
            resetMenuColorUnits();
            ++phase;
        } else if (--countdown < 0) {
            nextScreen = CLOSE;
            ++phase;
            setMenuTransitionSignalPositive(this);
            *demonstration = 1;
        }
        break;
    case 2:
        if (!pollMenuTransitionPending()) {
            advanceScreen();
            if (screen == COLOR_SELECT) {
                createMenuCornerImages(layers[IMAGE_LAYER]);
                createMenuCaptionSpawner(layers[IMAGE_LAYER]);
                createMenuRisingImageSpawner(layers[IMAGE_LAYER]);
                createMenuColorNameLight(layers[RULER_LAYER]);
                g_menuSideRuler->row = COLOR_ROW + choices[COLOR].index;
            }
        }
        break;
    }
}

void TaikenSequence::updateColorSelect()
{
    switch (phase) {
    case 0:
        ++phase;
        /* fall through */
    case 1:
        if (getPressedButtons(BUTTON_UP)) {
            if (choices[COLOR].step(-1))
                playMenuSound(MENU_SOUND_MOVE);
            else
                playMenuSound(MENU_SOUND_BLOCKED);
            g_menuSideRuler->row = COLOR_ROW + choices[COLOR].index;
        } else if (getPressedButtons(BUTTON_DOWN)) {
            if (choices[COLOR].step(1))
                playMenuSound(MENU_SOUND_MOVE);
            else
                playMenuSound(MENU_SOUND_BLOCKED);
            g_menuSideRuler->row = COLOR_ROW + choices[COLOR].index;
        } else if (getPressedButtons(CONFIRM_BUTTONS)) {
            playMenuSound(MENU_SOUND_CONFIRM);
            g_menuSideRuler->snap();
            confirmMenuColor(layers[IMAGE_LAYER]);
            nextScreen = VARIANT_SELECT;
            resetMenuVariantItems();
            startMenuBlur(layers[BLUR_LAYER]);
            ++phase;
        } else if (getPressedButtons(CANCEL_BUTTONS)) {
            playMenuSound(MENU_SOUND_CANCEL);
            leaveMenuColorSelect(layers[IMAGE_LAYER]);
            fadeOutMenuCar();
            nextScreen = TITLE;
            ++phase;
        }
        break;
    case 2:
        /* Forward and back both wait one frame before polling the transition. */
        if (nextScreen == VARIANT_SELECT)
            ++phase;
        else
            ++phase;
        break;
    case 3:
        if (!pollMenuTransitionPending())
            advanceScreen();
        break;
    }
}

void TaikenSequence::refreshVariantItems()
{
    if (choices[VARIANT].index == 0) {
        g_menuRacingItem->deselect();
        g_menuNormalItem->select();
        highlightMenuNormalItem();
    } else {
        g_menuRacingItem->select();
        g_menuNormalItem->deselect();
        highlightMenuRacingItem();
    }
}

void TaikenSequence::updateVariantSelect()
{
    switch (phase) {
    case 0:
        ++phase;
        g_menuSideRuler->row = VARIANT_ROW;
        refreshVariantItems();
        /* fall through */
    case 1:
        if (getPressedButtons(BUTTON_LEFT)) {
            playMenuSound(MENU_SOUND_SWITCH);
            choices[VARIANT].step(-1);
            refreshVariantItems();
        } else if (getPressedButtons(BUTTON_RIGHT)) {
            playMenuSound(MENU_SOUND_SWITCH);
            choices[VARIANT].step(1);
            refreshVariantItems();
        } else if (getPressedButtons(CONFIRM_BUTTONS)) {
            playMenuSound(MENU_SOUND_CONFIRM);
            g_menuSideRuler->snap();
            refreshVariantItems();
            collapseOtherMenuVariant(this, choices[VARIANT].index);
            nextScreen = TRANSMISSION_SELECT;
            resetMenuTransmissionItems();
            ++phase;
        } else if (getPressedButtons(CANCEL_BUTTONS)) {
            playMenuSound(MENU_SOUND_CANCEL);
            g_menuSideRuler->row = COLOR_ROW + choices[COLOR].index;
            endMenuBlur();
            createMenuColorNameLight(layers[RULER_LAYER]);
            nextScreen = COLOR_SELECT;
            ++phase;
        }
        break;
    case 2:
        if (nextScreen == COLOR_SELECT)
            ++phase;
        else
            ++phase;
        break;
    case 3:
        if (!pollMenuTransitionPending())
            advanceScreen();
        break;
    }
}

void TaikenSequence::refreshTransmissionItems()
{
    if (choices[TRANSMISSION].index == 0) {
        g_menuAutomaticItem->select();
        g_menuManualItem->deselect();
        highlightMenuAutomaticItem();
    } else {
        g_menuAutomaticItem->deselect();
        g_menuManualItem->select();
        highlightMenuManualItem();
    }
}

void TaikenSequence::updateTransmissionSelect()
{
    switch (phase) {
    case 0:
        ++phase;
        g_menuSideRuler->row = TRANSMISSION_ROW;
        refreshTransmissionItems();
        /* fall through */
    case 1:
        if (getPressedButtons(BUTTON_LEFT)) {
            playMenuSound(MENU_SOUND_SWITCH);
            choices[TRANSMISSION].step(-1);
            refreshTransmissionItems();
        } else if (getPressedButtons(BUTTON_RIGHT)) {
            playMenuSound(MENU_SOUND_SWITCH);
            choices[TRANSMISSION].step(1);
            refreshTransmissionItems();
        } else if (getPressedButtons(CONFIRM_BUTTONS)) {
            playMenuSound(MENU_SOUND_CONFIRM);
            g_menuSideRuler->snap();
            refreshTransmissionItems();
            collapseOtherMenuTransmission(this, choices[TRANSMISSION].index);
            nextScreen = VIBRATION_SELECT;
            resetMenuVibrationItems();
            ++phase;
        } else if (getPressedButtons(CANCEL_BUTTONS)) {
            playMenuSound(MENU_SOUND_CANCEL);
            g_menuSideRuler->row = VARIANT_ROW;
            returnToMenuVariantSelect(this);
            nextScreen = VARIANT_SELECT;
            ++phase;
        }
        break;
    case 2:
        if (!pollMenuTransitionPending())
            advanceScreen();
        break;
    }
}

void TaikenSequence::refreshVibrationItems()
{
    if (choices[VIBRATION].index == 0) {
        g_menuVibrationOnItem->deselect();
        g_menuVibrationOffItem->select();
        highlightMenuVibrationOffItem();
    } else {
        g_menuVibrationOnItem->select();
        g_menuVibrationOffItem->deselect();
        highlightMenuVibrationOnItem();
    }
}

void TaikenSequence::updateVibrationSelect()
{
    switch (phase) {
    case 0:
        ++phase;
        g_menuSideRuler->row = VIBRATION_ROW;
        refreshVibrationItems();
        /* fall through */
    case 1:
        /* "On" is the left item and has the higher number. */
        if (getPressedButtons(BUTTON_LEFT)) {
            playMenuSound(MENU_SOUND_SWITCH);
            choices[VIBRATION].step(1);
            refreshVibrationItems();
        } else if (getPressedButtons(BUTTON_RIGHT)) {
            playMenuSound(MENU_SOUND_SWITCH);
            choices[VIBRATION].step(-1);
            refreshVibrationItems();
        } else if (getPressedButtons(CONFIRM_BUTTONS)) {
            playMenuSound(MENU_SOUND_START);
            g_menuSideRuler->snap();
            refreshVibrationItems();
            collapseOtherMenuVibration(this, choices[VIBRATION].index);
            nextScreen = CLOSE;
            *demonstration = 0;
            ++phase;
        } else if (getPressedButtons(CANCEL_BUTTONS)) {
            playMenuSound(MENU_SOUND_CANCEL);
            g_menuSideRuler->row = TRANSMISSION_ROW;
            returnToMenuTransmissionSelect(this);
            nextScreen = TRANSMISSION_SELECT;
            ++phase;
        }
        break;
    case 2:
        if (!pollMenuTransitionPending())
            advanceScreen();
        break;
    }
}

/* Fades out, stops the movie and wakes the thread that waits for the menu. */
void TaikenSequence::updateClosing()
{
    switch (phase) {
    case 0:
        createMenuFadeOut(layers[FADE_LAYER]);
        ++phase;
        /* fall through */
    case 1:
        if (!pollMenuTransitionPending()) {
            for (int i = 0; i < LAYER_COUNT; ++i)
                layers[i]->finish();
            ++phase;
        }
        break;
    case 2:
        g_menuMovie.update();
        if (!g_menuMovie.stop())
            ++phase;
        break;
    case 3:
        g_menuMovie.update();
        if (g_menuMovie.stopped())
            ++phase;
        break;
    case 4:
        release();
        closeTopMenu(threadId);
        break;
    }
}

TaikenSequence::TaikenSequence(Object *parent, int *demonstration, MenuSettings *settings) :
    demonstration(demonstration), settings(settings), screen(INITIALIZE), nextScreen(NONE),
    phase(0), countdown(0)
{
    g_controllerManager.attach(&control, 0);
    threadId = GetThreadId();
    g_menuTextureFile = (TexFile *)loadVolumeFile("menu/texture.img", 0, 0);
    pgluMapTexFile(g_menuTextureFile);
    g_menuShowroom.initialize();
    g_menuShowroom.loadReflectionImage("menu/sphere.raw");
    g_menuMovie.open("\\MOVIE\\TOPBG45.PSS;1", 640, 224, 0, tmpMpeg::Loop);
    g_menuMovie.player->play(g_menuMovie.repeat);
    clearMenuTransitionSignal();
    appendTo(parent);
    playMenuMusic(0);
}

void TaikenSequence::release()
{
    settings->color = choices[COLOR].getIndex();
    settings->transmission = choices[TRANSMISSION].getIndex();
    settings->variant = choices[VARIANT].getIndex();
    settings->vibration = choices[VIBRATION].getIndex();
    stopMenuMusic();
    setMenuTransitionSignalNegative();
    MenuMovie *movie = &g_menuMovie;
    if (movie->player) {
        movie->player->fini();
        delete movie->player;
        movie->player = 0;
    }
    g_menuShowroom.freeReflectionImage();
    if (g_menuTextureFile) {
        free(g_menuTextureFile);
        g_menuTextureFile = 0;
    }
    g_controllerManager.detach(&control);
}

/* Dispatch the current screen's phase machine and then mirror the selected options to the showroom. */
void TaikenSequence::update()
{
    if (g_menuMovie.player)
        g_menuMovie.player->wake();
    if (getHeldButtons(BUTTON_SELECT))
        g_menuShowroom.antialias = 0;
    else
        g_menuShowroom.antialias = 1;

    switch (screen) {
    case INITIALIZE:
        initialize();
        break;
    case TITLE:
        updateTitle();
        break;
    case COLOR_SELECT:
        updateColorSelect();
        break;
    case VARIANT_SELECT:
        updateVariantSelect();
        break;
    case TRANSMISSION_SELECT:
        updateTransmissionSelect();
        break;
    case VIBRATION_SELECT:
        updateVibrationSelect();
        break;
    case CLOSE:
        updateClosing();
        break;
    case NONE: break;
    }

    g_menuShowroom.color = choices[COLOR].index;
    if (getHeldButtons(SHOULDER_BUTTONS))
        g_menuShowroom.brakeLights = 1;
    else
        g_menuShowroom.brakeLights = 0;
}

void TaikenSequence::draw()
{
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pglDisable(PGL_DEPTH_TEST);
    pglColorMask(1, 1, 1, 1);
    pglTexParameter(PGL_TEXTURE_HAS_ALPHA, 1);
    pglTexParameter(PGL_TEXTURE_FUNCTION, PGL_MODULATE);
}
