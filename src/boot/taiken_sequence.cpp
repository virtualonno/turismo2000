#include "app_display.h"
#include "c_library.h"
#include "game_sound.h"
#include "menu_constructors.h"
#include "menu_movie.h"
#include "menu_showroom.h"
#include "menu_type_info.h"
#include "pglu.h"
#include "taiken_sequence.h"
#include "volume.h"

using namespace gt2k_menu;

extern int g_menuTransitionSignal;

extern Model *g_menuCarModel, *g_menuCarReflection;
extern SideRuler *g_menuSideRuler;
extern MpegImage *g_menuMovieImage;
extern Image<1> *g_menuTitleLogo, *g_menuPressStart;
extern PeakLight *g_menuPressStartLight;
extern SelectColorUnit *g_menuWhiteUnit, *g_menuSilverUnit, *g_menuBlackUnit, *g_menuRedUnit;
extern SelectColorUnit *g_menuYellowUnit;
extern PeakLight *g_menuColorNameLight;
extern Transitive<1> *g_menuCaptionSpawner, *g_menuRisingImageSpawner;
extern Image<1> *g_menuCornerLeftImage, *g_menuCornerRightImage;
extern RulerUnit *g_menuNormalItem, *g_menuRacingItem;
extern Blur2D *g_menuBlur;
extern RulerUnit *g_menuAutomaticItem, *g_menuManualItem;
extern RulerUnit *g_menuVibrationOnItem, *g_menuVibrationOffItem, *g_menuVibrationTitle;

/* The animations report their end with this signal. */

extern "C" void clearMenuTransitionSignal()
{
    g_menuTransitionSignal = 0;
}

extern "C" void setMenuTransitionSignalNegative()
{
    g_menuTransitionSignal = -1;
}

extern "C" void setMenuTransitionSignalPositive(MenuScriptObject *)
{
    g_menuTransitionSignal = 1;
}

extern "C" int pollMenuTransitionPending()
{
    if (g_menuTransitionSignal) {
        g_menuTransitionSignal = 0;
        return 0;
    }
    return 1;
}

void applyMenuImageRenderState(Drawable *)
{
    pglDisable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
}

void applyMenuBackdropGradientRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ADD_FIXED, 1.0f);
}

void applyMenuFadeRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
}

extern "C" void createMenuFadeIn(Object *parent)
{
    Rectangle<1> *fade = new Rectangle<1>(parent);
    fade->start(g_menuFadeInScript);
    fade->drawCallback = applyMenuFadeRenderState;
}

extern "C" void createMenuFadeOut(Object *parent)
{
    Rectangle<1> *fade = new Rectangle<1>(parent);
    fade->start(g_menuFadeOutScript);
    fade->drawCallback = applyMenuFadeRenderState;
}

void applyMenuBackdropImageRenderState(Drawable *)
{
    pglDisable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pglColorMask(1, 1, 1, 0);
}

extern "C" void createMenuBackdropGradients(Object *parent)
{
    Rectangle<1> *upper = new Rectangle<1>(parent);
    upper->start(g_menuUpperGradientScript);
    upper->stop();
    upper->drawCallback = applyMenuBackdropGradientRenderState;

    Rectangle<1> *lower = new Rectangle<1>(parent);
    lower->start(g_menuLowerGradientScript);
    lower->stop();
    lower->drawCallback = applyMenuBackdropGradientRenderState;
}

extern "C" void createMenuBackdropImages(Object *parent)
{
    Image<1> *first = new Image<1>(g_menuTextureFile, 0, parent);
    first->start(g_menuBackdropImage0Script);
    first->stop();
    first->drawCallback = applyMenuBackdropImageRenderState;

    Image<1> *second = new Image<1>(g_menuTextureFile, 10, parent);
    second->start(g_menuBackdropImage10Script);
    second->stop();
    second->drawCallback = applyMenuImageRenderState;
}

extern "C" void createMenuCarModel(Object *parent)
{
    g_menuCarModel = new Model(0, parent);
    g_menuCarModel->start(g_menuCarFadeInScript);
    g_menuCarModel->params[2] = 0.0f;
}

extern "C" void createMenuCarReflection(Object *parent)
{
    CameraMan *cameraMan = new CameraMan(parent);
    cameraMan->start(g_menuCameraApproachScript);
    cameraMan->setCameraAngles();

    g_menuCarReflection = new Model(0, parent);
    g_menuCarReflection->start(g_menuReflectionFadeInScript);
    g_menuCarReflection->params[0] = 6.0f;
    g_menuCarReflection->params[1] = 6.0f;
    g_menuCarReflection->params[2] = 1.0f;
}

void fadeOutMenuCar()
{
    g_menuCarModel->start(g_menuCarFadeOutScript);
    g_menuCarReflection->start(g_menuReflectionFadeOutScript);
}

extern "C" void brightenMenuCar()
{
    g_menuCarModel->start(g_menuCarBrightenScript);
    g_menuCarReflection->start(g_menuReflectionBrightenScript);
}

extern "C" void dimMenuCar()
{
    g_menuCarModel->start(g_menuCarDimScript);
    g_menuCarReflection->start(g_menuReflectionDimScript);
}

extern "C" void createMenuSideRuler(Object *parent)
{
    g_menuSideRuler = new SideRuler(g_menuTextureFile, 16, parent);
    g_menuSideRuler->start(g_menuSideRulerPlaceScript);
    g_menuSideRuler->stop();
    g_menuSideRuler->drawCallback = applyMenuImageRenderState;
}

extern "C" void createMenuMovieImage(Object *parent)
{
    g_menuMovieImage = new MpegImage(parent);
    g_menuMovieImage->start(g_menuMovieFadeInScript);
    g_menuMovieImage->drawCallback = applyMenuImageRenderState;
}

void applyMenuPressStartRenderState(Drawable *)
{
    pglDisable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pglColorMask(1, 1, 1, 1);
}

void applyMenuLightRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ADD_ALPHA, 1.0f);
}

extern "C" void createMenuTitle(Object *parent)
{
    g_menuSideRuler->row = 0;

    g_menuTitleLogo = new Image<1>(g_menuTextureFile, 13, parent);
    g_menuTitleLogo->start(g_menuTitleLogoFadeInScript);
    g_menuTitleLogo->drawCallback = applyMenuImageRenderState;

    g_menuPressStart = new Image<1>(g_menuTextureFile, 9, parent);
    g_menuPressStart->start(g_menuPressStartFadeInScript);
    g_menuPressStart->drawCallback = applyMenuPressStartRenderState;

    g_menuPressStartLight = new PeakLight(g_menuPressStart);
    g_menuPressStartLight->start(g_menuPressStartLightScript);
    g_menuPressStartLight->drawCallback = applyMenuLightRenderState;
}

void applyMenuLightBurstRenderState(Drawable *)
{
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ADD_FIXED, 1.0f);
}

extern "C" void leaveMenuTitle(Object *parent)
{
    g_menuTitleLogo->start(g_menuTitleLogoFadeOutScript);
    g_menuPressStartLight->finish();
    g_menuPressStart->start(g_menuPressStartCollapseScript);

    for (int i = 0; i < 15; ++i) {
        PeakLight *light = new PeakLight(parent);
        light->start(g_menuTitleLightBurstScript);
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

void applyMenuColorSwatchRenderState(Drawable *)
{
    pglDisable(PGL_BLEND);

    int x = toPixelsX(16.4285736f);
    int y = toPixelsY(60.1428566f);
    int width = toPixelsX(7.0f);
    int height = toPixelsY(7.0f);
    pglScissor(x - width / 2, y - height / 2, width, height);
}

void applyMenuColorNameRenderState(Drawable *)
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

extern "C" void createMenuColorUnits(Object *parent)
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

extern "C" void resetMenuColorUnits()
{
    g_menuWhiteUnit->start(g_menuColorSwatchPlaceScript, g_menuColorNamePlaceScript);
    g_menuSilverUnit->start(g_menuColorSwatchPlaceScript, g_menuColorNamePlaceScript);
    g_menuBlackUnit->start(g_menuColorSwatchPlaceScript, g_menuColorNamePlaceScript);
    g_menuRedUnit->start(g_menuColorSwatchPlaceScript, g_menuColorNamePlaceScript);
    g_menuYellowUnit->start(g_menuColorSwatchPlaceScript, g_menuColorNamePlaceScript);

    g_menuWhiteUnit->stop();
    g_menuSilverUnit->stop();
    g_menuBlackUnit->stop();
    g_menuRedUnit->stop();
    g_menuYellowUnit->stop();
}

void collapseMenuColorNames()
{
    g_menuWhiteUnit->startName(g_menuColorNameCollapseScript);
    g_menuSilverUnit->startName(g_menuColorNameCollapseScript);
    g_menuBlackUnit->startName(g_menuColorNameCollapseScript);
    g_menuRedUnit->startName(g_menuColorNameCollapseScript);
    g_menuYellowUnit->startName(g_menuColorNameCollapseScript);
}

extern "C" void createMenuColorNameLight(Object *parent)
{
    g_menuColorNameLight = new PeakLight(parent);
    g_menuColorNameLight->drawCallback = applyMenuLightRenderState;
    g_menuColorNameLight->start(g_menuColorNameLightScript);
}

/* Two captions that take turns run through the picture. */
extern "C" void createMenuCaptionSpawner(Object *parent)
{
    g_menuCaptionSpawner = new Transitive<1>(parent);
    g_menuCaptionSpawner->start(g_menuCaptionSpawnScript);
}

extern "C" void createMenuCaptionImage21(MenuScriptObject *parent)
{
    Image<1> *caption = new Image<1>(g_menuTextureFile, 21, parent);
    caption->start(g_menuCaptionImage21Script);
    caption->drawCallback = applyMenuImageRenderState;
}

extern "C" void createMenuCaptionImage6(MenuScriptObject *parent)
{
    Image<1> *caption = new Image<1>(g_menuTextureFile, 6, parent);
    caption->start(g_menuCaptionImage6Script);
    caption->drawCallback = applyMenuImageRenderState;
}

extern "C" void createMenuCornerImages(Object *parent)
{
    g_menuCornerLeftImage = new Image<1>(g_menuTextureFile, 8, parent);
    g_menuCornerLeftImage->start(g_menuCornerImage8FadeInScript);
    g_menuCornerLeftImage->drawCallback = applyMenuImageRenderState;

    g_menuCornerRightImage = new Image<1>(g_menuTextureFile, 4, parent);
    g_menuCornerRightImage->start(g_menuCornerImage4FadeInScript);
    g_menuCornerRightImage->drawCallback = applyMenuImageRenderState;
}

/* Five images rise one after the other, over and over. */
extern "C" void createMenuRisingImageSpawner(Object *parent)
{
    g_menuRisingImageSpawner = new Transitive<1>(parent);
    g_menuRisingImageSpawner->start(g_menuRisingImageSpawnScript);
}

extern "C" void createMenuRisingImage3(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 3, parent);
    image->start(g_menuRisingImage3Script, 0);
    image->start(g_menuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

extern "C" void createMenuRisingImage17(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 17, parent);
    image->start(g_menuRisingImage17Script, 0);
    image->start(g_menuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

extern "C" void createMenuRisingImage15(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 15, parent);
    image->start(g_menuRisingImage15Script, 0);
    image->start(g_menuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

extern "C" void createMenuRisingImage7(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 7, parent);
    image->start(g_menuRisingImage7Script, 0);
    image->start(g_menuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

extern "C" void createMenuRisingImage5(MenuScriptObject *parent)
{
    Image<2> *image = new Image<2>(g_menuTextureFile, 5, parent);
    image->start(g_menuRisingImage5Script, 0);
    image->start(g_menuRisingImageFadeScript, 1);
    image->drawCallback = applyMenuImageRenderState;
}

extern "C" void confirmMenuColor(Object *parent)
{
    collapseMenuColorNames();
    g_menuColorNameLight->finish();

    for (int i = 0; i < 27; ++i) {
        PeakLight *light = new PeakLight(parent);
        light->start(g_menuColorLightBurstScript);
        light->drawCallback = applyMenuLightBurstRenderState;
        light->x += i * 1.5f;
    }
}

extern "C" void leaveMenuColorSelect(Object *)
{
    g_menuSideRuler->row = 0;
    g_menuCaptionSpawner->start(g_menuCaptionStopScript);
    g_menuRisingImageSpawner->start(g_menuRisingImageStopScript);
    g_menuCornerLeftImage->start(g_menuCornerImage8FadeOutScript);
    g_menuCornerRightImage->start(g_menuCornerImage4FadeOutScript);
    g_menuColorNameLight->finish();
}

extern "C" void applyMenuItemRenderState(Drawable *)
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

void createMenuVariantItems(Object *parent)
{
    g_menuNormalItem = new RulerUnit(g_menuTextureFile, 14, g_menuSideRuler, 20, parent);
    g_menuNormalItem->drawCallback = applyMenuItemRenderState;
    g_menuNormalItem->stop();

    g_menuRacingItem = new RulerUnit(g_menuTextureFile, 1, g_menuSideRuler, 20, parent);
    g_menuRacingItem->drawCallback = applyMenuItemRenderState;
    g_menuRacingItem->stop();
}

void highlightMenuNormalItem()
{
    g_menuNormalItem->start(g_menuItemHighlightScript);
    g_menuRacingItem->start(g_menuItemDimScript);
    g_menuRacingItem->stop();
}

void highlightMenuRacingItem()
{
    g_menuRacingItem->start(g_menuItemHighlightScript);
    g_menuNormalItem->start(g_menuItemDimScript);
    g_menuNormalItem->stop();
}

void resetMenuVariantItems()
{
    g_menuNormalItem->start(g_menuNormalItemPlaceScript);
    g_menuRacingItem->start(g_menuRacingItemPlaceScript);
    g_menuNormalItem->stop();
    g_menuRacingItem->stop();
}

/* From the second screen on, the picture behind the choices is blurred and dark. */
void startMenuBlur(Object *parent)
{
    g_menuBlur = new Blur2D(parent);
    g_menuBlur->start(g_menuBlurGrowScript);
    g_menuSideRuler->start(g_menuSideRulerFadeOutScript);
    dimMenuCar();
}

void collapseOtherMenuVariant(Object *, int racing)
{
    if (racing) {
        g_menuNormalItem->start(g_menuVariantCollapseScript);
        g_menuRacingItem->stop();
    } else {
        g_menuNormalItem->stop();
        g_menuRacingItem->start(g_menuVariantCollapseScript);
    }
}

void endMenuBlur()
{
    g_menuBlur->start(g_menuBlurShrinkScript);
    g_menuSideRuler->start(g_menuSideRulerFadeInScript);
    resetMenuColorUnits();
    brightenMenuCar();
}

void createMenuTransmissionItems(Object *parent)
{
    g_menuAutomaticItem = new RulerUnit(g_menuTextureFile, 12, g_menuSideRuler, 25, parent);
    g_menuAutomaticItem->drawCallback = applyMenuItemRenderState;
    g_menuAutomaticItem->stop();

    g_menuManualItem = new RulerUnit(g_menuTextureFile, 2, g_menuSideRuler, 25, parent);
    g_menuManualItem->drawCallback = applyMenuItemRenderState;
    g_menuManualItem->stop();
}

void highlightMenuAutomaticItem()
{
    g_menuAutomaticItem->start(g_menuItemHighlightScript);
    g_menuManualItem->start(g_menuItemDimScript);
    g_menuManualItem->stop();
}

void highlightMenuManualItem()
{
    g_menuManualItem->start(g_menuItemHighlightScript);
    g_menuAutomaticItem->start(g_menuItemDimScript);
    g_menuAutomaticItem->stop();
}

void resetMenuTransmissionItems()
{
    g_menuAutomaticItem->start(g_menuAutomaticItemPlaceScript);
    g_menuManualItem->start(g_menuManualItemPlaceScript);
    g_menuAutomaticItem->stop();
    g_menuManualItem->stop();
}

void collapseOtherMenuTransmission(Object *, int manual)
{
    if (manual) {
        g_menuAutomaticItem->start(g_menuTransmissionCollapseScript);
        g_menuManualItem->stop();
    } else {
        g_menuAutomaticItem->stop();
        g_menuManualItem->start(g_menuTransmissionCollapseScript);
    }
}

void returnToMenuVariantSelect(Object *parent)
{
    resetMenuVariantItems();
    new Timer(parent, setMenuTransitionSignalPositive, 0.5f);
}

void createMenuVibrationItems(Object *parent)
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

void highlightMenuVibrationOnItem()
{
    g_menuVibrationOnItem->start(g_menuItemHighlightScript);
    g_menuVibrationOffItem->start(g_menuItemDimScript);
    g_menuVibrationOffItem->stop();
}

void highlightMenuVibrationOffItem()
{
    g_menuVibrationOffItem->start(g_menuItemHighlightScript);
    g_menuVibrationOnItem->start(g_menuItemDimScript);
    g_menuVibrationOnItem->stop();
}

void resetMenuVibrationItems()
{
    g_menuVibrationOnItem->start(g_menuVibrationOnItemPlaceScript);
    g_menuVibrationOffItem->start(g_menuVibrationOffItemPlaceScript);
    g_menuVibrationTitle->start(g_menuVibrationTitlePlaceScript);
    g_menuVibrationOnItem->stop();
    g_menuVibrationOffItem->stop();
    g_menuVibrationTitle->stop();
}

void collapseOtherMenuVibration(Object *, int vibration)
{
    if (vibration) {
        g_menuVibrationOnItem->stop();
        g_menuVibrationOffItem->start(g_menuVibrationCollapseScript);
    } else {
        g_menuVibrationOnItem->start(g_menuVibrationCollapseScript);
        g_menuVibrationOffItem->stop();
    }
}

void returnToMenuTransmissionSelect(Object *parent)
{
    resetMenuTransmissionItems();
    new Timer(parent, setMenuTransitionSignalPositive, 0.5f);
}

enum {
    CONFIRM_BUTTONS = BUTTON_START | BUTTON_CIRCLE | BUTTON_CROSS,
    CANCEL_BUTTONS = BUTTON_TRIANGLE | BUTTON_SQUARE,
    SHOULDER_BUTTONS = BUTTON_L1 | BUTTON_L2 | BUTTON_R1 | BUTTON_R2
};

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

/* The functions that the compiler writes for the classes and for the class templates. */

extern const char g_menuTexEndTypeName[];
extern const char g_menuTexBeginTypeName[];
extern const char g_menuImage2TypeName[];
extern const char g_menuTransitive2TypeName[];
extern const char g_menuRectangle1TypeName[];
extern const char g_menuImage1TypeName[];
extern const char g_menuTransitive1TypeName[];
extern const char g_taikenSequenceTypeName[];

extern "C" void updateMenuTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

extern "C" void updateMenuTransitive2(Transitive<2> *object)
{
    typedef Transitive<2> DualTrackTransitive;
    object->DualTrackTransitive::update();
}

void TexEnd::draw()
{
    if (g_menuRenderState.textureAddress >= 0) {
        g_appDisplay.freeTextureMemory(g_menuRenderState.textureAddress);
        g_menuRenderState.textureAddress = -1;
    }
}

extern "C" int *getMenuTexEndTypeInfo()
{
    if (!__tiQ29gt2k_menu6TexEnd[0]) {
        getMenuObjectTypeInfo();
        __rtti_si(__tiQ29gt2k_menu6TexEnd, g_menuTexEndTypeName, (const std::type_info *)__tiQ29gt2k_menu6Object);
    }
    return __tiQ29gt2k_menu6TexEnd;
}

extern "C" void destroyMenuTexEnd(TexEnd *object, int flags) __asm__("_$_Q29gt2k_menu6TexEnd");
extern "C" void destroyMenuTexEnd(TexEnd *object, int flags)
{
    object->TexEnd::~TexEnd();
    if (flags & 1)
        Object::operator delete(object);
}

void TexBegin::draw()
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

extern "C" int *getMenuTexBeginTypeInfo()
{
    if (!__tiQ29gt2k_menu8TexBegin[0]) {
        getMenuObjectTypeInfo();
        __rtti_si(__tiQ29gt2k_menu8TexBegin, g_menuTexBeginTypeName, (const std::type_info *)__tiQ29gt2k_menu6Object);
    }
    return __tiQ29gt2k_menu8TexBegin;
}

extern "C" void destroyMenuTexBegin(TexBegin *object, int flags)
    __asm__("_$_Q29gt2k_menu8TexBegin");
extern "C" void destroyMenuTexBegin(TexBegin *object, int flags)
{
    object->TexBegin::~TexBegin();
    if (flags & 1)
        Object::operator delete(object);
}

extern "C" int *getMenuImage2TypeInfo()
{
    if (!__tiQ29gt2k_menut5Image1i2[0]) {
        getMenuTransitive2TypeInfo();
        __rtti_si(__tiQ29gt2k_menut5Image1i2, g_menuImage2TypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i2);
    }
    return __tiQ29gt2k_menut5Image1i2;
}

extern "C" void destroyMenuImage2(Image<2> *image, int flags) __asm__("_$_Q29gt2k_menut5Image1i2");
extern "C" void destroyMenuImage2(Image<2> *image, int flags)
{
    typedef Image<2> DualTrackImage;
    image->DualTrackImage::~DualTrackImage();
    if (flags & 1)
        Object::operator delete(image);
}

extern "C" int *getMenuTransitive2TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i2[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i2, g_menuTransitive2TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i2;
}

extern "C" void destroyMenuTransitive2(Transitive<2> *object, int flags)
    __asm__("_$_Q29gt2k_menut10Transitive1i2");
extern "C" void destroyMenuTransitive2(Transitive<2> *object, int flags)
{
    typedef Transitive<2> DualTrackTransitive;
    object->DualTrackTransitive::~DualTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}

extern "C" int *getMenuRectangle1TypeInfo()
{
    if (!g_menuRectangleTypeInfo[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(g_menuRectangleTypeInfo, g_menuRectangle1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return g_menuRectangleTypeInfo;
}

extern "C" void destroyMenuSingleTrackRectangle(Rectangle<1> *rectangle, int flags)
    __asm__("_$_Q29gt2k_menut9Rectangle1i1");
extern "C" void destroyMenuSingleTrackRectangle(Rectangle<1> *rectangle, int flags)
{
    typedef Rectangle<1> SingleTrackRectangle;
    rectangle->SingleTrackRectangle::~SingleTrackRectangle();
    if (flags & 1)
        Object::operator delete(rectangle);
}

extern "C" int *getMenuImage1TypeInfo()
{
    if (!__tiQ29gt2k_menut5Image1i1[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menut5Image1i1, g_menuImage1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menut5Image1i1;
}

extern "C" void destroyMenuImage1(Image<1> *image, int flags) __asm__("_$_Q29gt2k_menut5Image1i1");
extern "C" void destroyMenuImage1(Image<1> *image, int flags)
{
    typedef Image<1> SingleTrackImage;
    image->SingleTrackImage::~SingleTrackImage();
    if (flags & 1)
        Object::operator delete(image);
}

extern "C" int *getMenuTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_menuTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void destroyMenuTransitive1(Transitive<1> *object, int flags)
    __asm__("_$_Q29gt2k_menut10Transitive1i1");
extern "C" void destroyMenuTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}

extern "C" void advanceTaikenScreen(TaikenSequence *sequence)
    __asm__("advanceScreen__Q29gt2k_menu14TaikenSequence");
extern "C" void advanceTaikenScreen(TaikenSequence *sequence)
{
    sequence->advanceScreen();
}

extern "C" void setTaikenScreen(TaikenSequence *sequence, TaikenSequence::Screen screen)
    __asm__("setScreen__Q29gt2k_menu14TaikenSequenceQ39gt2k_menu14TaikenSequence6Screen");
extern "C" void setTaikenScreen(TaikenSequence *sequence, TaikenSequence::Screen screen)
{
    sequence->setScreen(screen);
}

extern "C" int getTaikenPressedButtons(TaikenSequence *sequence, int mask)
    __asm__("getPressedButtons__Q29gt2k_menu14TaikenSequencei");
extern "C" int getTaikenPressedButtons(TaikenSequence *sequence, int mask)
{
    return sequence->getPressedButtons(mask);
}

extern "C" int getTaikenHeldButtons(TaikenSequence *sequence, int mask)
    __asm__("getHeldButtons__Q29gt2k_menu14TaikenSequencei");
extern "C" int getTaikenHeldButtons(TaikenSequence *sequence, int mask)
{
    return sequence->getHeldButtons(mask);
}

extern "C" int *getTaikenSequenceTypeInfo()
{
    if (!__tiQ29gt2k_menu14TaikenSequence[0]) {
        getMenuObjectTypeInfo();
        __rtti_si(__tiQ29gt2k_menu14TaikenSequence, g_taikenSequenceTypeName,
                  (const std::type_info *)__tiQ29gt2k_menu6Object);
    }
    return __tiQ29gt2k_menu14TaikenSequence;
}

extern "C" void destroyTaikenSequence(TaikenSequence *sequence, int flags)
    __asm__("_$_Q29gt2k_menu14TaikenSequence");
extern "C" void destroyTaikenSequence(TaikenSequence *sequence, int flags)
{
    sequence->TaikenSequence::~TaikenSequence();
    if (flags & 1)
        Object::operator delete(sequence);
}
