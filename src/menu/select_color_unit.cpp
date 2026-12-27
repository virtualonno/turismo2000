/* Updates and draws the swatch and label drawables for a color-selection row. */
#pragma implementation "select_color_unit.h"

#include "select_color_unit.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

void SelectColorUnit::update()
{
    swatch.update();
    name.update();
}

void SelectColorUnit::draw()
{
    float rows = ruler->params[0];
    float y = -(ruler->motion.position - ruler->height / rows * row);

    /* Nothing to draw while both parts are further from the middle than their height. */
    Drawable *part = &swatch;
    if (y < -part->height || y > part->height) {
        part = &name;
        if (y < -part->height || y > part->height)
            return;
    }

    Drawable *first = &swatch;
    Drawable *second = &name;
    first->y = y + first->params[0];
    second->y = y + second->params[0];
    first->Drawable::draw();
    second->Drawable::draw();
    openMenuScissor(MENU_WIDTH, MENU_HEIGHT);
}
