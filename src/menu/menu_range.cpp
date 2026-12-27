/* Implements bounded menu selection movement with wraparound and clamped endpoints. */
#include "menu_range.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

/* Advance the menu index with wraparound or clamped bounds. */
int MenuRange::step(int delta)
{
    int old = index;
    index += delta;
    if (mode == WRAP) {
        while (index < first)
            index += limit - first;
        while (index >= limit)
            index -= limit - first;
    } else {
        if (index < first)
            index = first;
        if (index >= limit)
            index = limit - 1;
    }
    return old != index;
}
