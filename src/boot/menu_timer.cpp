#include "menu_type_info.h"
#include "menu_widgets.h"

using namespace gt2k_menu;

void Timer::update()
{
    if (--frames < 0) {
        callback(this);
        finish();
    }
}

Timer::Timer(Object *parent, Callback callback, float seconds) : Object(parent)
{
    this->callback = callback;
    frames = (int)(seconds * 60.0f);
}

/* The functions that the compiler writes for the class. */

extern const char g_menuTimerTypeName[];

extern "C" int *getMenuTimerTypeInfo()
{
    if (!__tiQ29gt2k_menu5Timer[0]) {
        getMenuObjectTypeInfo();
        __rtti_si(__tiQ29gt2k_menu5Timer, g_menuTimerTypeName, (const std::type_info *)__tiQ29gt2k_menu6Object);
    }
    return __tiQ29gt2k_menu5Timer;
}

extern "C" void destroyMenuTimer(Timer *timer, int flags) __asm__("_$_Q29gt2k_menu5Timer");
extern "C" void destroyMenuTimer(Timer *timer, int flags)
{
    timer->Timer::~Timer();
    if (flags & 1)
        Object::operator delete(timer);
}
