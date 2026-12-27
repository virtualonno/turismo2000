/* Draws menu ruler rows against the scrolling ruler and menu scissor. */
#pragma implementation "ruler_unit.h"

#include "ruler_unit.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

void RulerUnit::draw()
{
    y = ruler->getRowY(row, params[0]);
    if (selected) {
        float normalWidth = width;
        float normalHeight = height;
        width *= 1.5f;
        height *= 1.5f;
        Drawable::draw();
        width = normalWidth;
        height = normalHeight;
    } else {
        Drawable::draw();
    }
    openMenuScissor(142.85715f, 100.0f);
}
