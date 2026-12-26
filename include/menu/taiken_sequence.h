#ifndef TAIKEN_SEQUENCE_H
#define TAIKEN_SEQUENCE_H

#pragma interface

#include "control.h"
#include "menu_transitive.h"
#include "menu_range.h"

namespace gt2k_menu {
/* The course of the menu: title, colour, variant, transmission, vibration. Each screen has
   its own phases: it starts, waits for a button and then for the end of the animations. */
class TaikenSequence : public Object {
public:
    enum Screen {
        INITIALIZE, TITLE, COLOR_SELECT, VARIANT_SELECT, TRANSMISSION_SELECT, VIBRATION_SELECT,
        CLOSE, NONE
    };

    enum { COLOR, VARIANT, TRANSMISSION, VIBRATION, CHOICE_COUNT };

    enum {                      /* groups of objects, in the order in which they draw */
        REFLECTION_LAYER, GRADIENT_LAYER, MOVIE_LAYER, CAR_LAYER, IMAGE_LAYER, RULER_LAYER,
        BLUR_LAYER, ITEM_LAYER, FADE_LAYER, LAYER_COUNT
    };

    enum {                      /* rows of the ruler */
        COLOR_ROW = 10, VARIANT_ROW = 20, TRANSMISSION_ROW = 25, VIBRATION_ROW = 30
    };

    TaikenSequence(Object *parent, int *demonstration, MenuSettings *settings);
    int getHeldButtons(int mask) { return control.getHeldButtons() & mask; }
    int getPressedButtons(int mask) { return control.getPressedButtons() & mask; }
    void setScreen(Screen screen)
    {
        this->screen = screen;
        nextScreen = NONE;
        phase = 0;
        countdown = 0;
    }
    void advanceScreen() { setScreen(nextScreen); }
    virtual void update();
    virtual void draw();

private:
    void initialize();
    void updateTitle();
    void updateColorSelect();
    void refreshVariantItems();
    void updateVariantSelect();
    void refreshTransmissionItems();
    void updateTransmissionSelect();
    void refreshVibrationItems();
    void updateVibrationSelect();
    void updateClosing();
    void release();

    int *demonstration;         /* set when nobody presses START in time */
    MenuSettings *settings;
    Screen screen, nextScreen;
    int phase;
    int countdown;              /* frames until the demonstration starts */
    Control control;
    int threadId;               /* sleeps until the menu is over */
    Object *layers[LAYER_COUNT];
    MenuRange choices[CHOICE_COUNT];
};

}

/* Ends the menu and wakes the thread that sleeps in runTopMenu. */
extern "C" void closeTopMenu(int thread);

#endif
