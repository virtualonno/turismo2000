/* Provides frame-counted completion callbacks for menu objects. */
#pragma implementation "menu_timer.h"

#include "menu_timer.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

using namespace gt2k_menu;

void Timer::update()
{
    if (--frames < 0) {
        callback(this);
        finish();
    }
}
