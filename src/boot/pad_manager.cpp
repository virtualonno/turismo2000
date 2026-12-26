#include <eekernel.h>
#define __EMBEDDED_CXX__
#include <new>
#include "control.h"

extern "C" int scePadInit(int);
extern "C" int scePadEnd();

void ControlManagerClass::initialize()
{
    int i;
    for (i = 0; i < SLOT_COUNT; ++i) {
        PSPort *pad = &slots[i];
        pad->port = i >> 2;
        pad->slot = i & (SLOTS_PER_PORT - 1);
        pad->state = CONTROL_DISCONNECTED;
    }
    scePadInit(0);
    for (i = 0; i < SLOT_COUNT; i += SLOTS_PER_PORT)
        slots[i].open();
    first = 0;
    g_idleControl.state = CONTROL_CONNECTED;
    g_idleControl.type = -1;
    g_idleControl.mode = -1;
    g_idleControl.buttons = 0;
    unsigned char *last = &g_idleControl.analog[ANALOG_COUNT - 1];
    for (i = ANALOG_COUNT - 1; i >= 0; --i)
        *last-- = 0;
}

void ControlManagerClass::shutdown()
{
    scePadEnd();
}

void ControlManagerClass::update()
{
    for (int i = 0; i < SLOT_COUNT / SLOTS_PER_PORT; i++)
        slots[i * SLOTS_PER_PORT].update();
    for (Control *control = first; control; control = control->next) {
        control->previousButtons = control->buttons;
        if (control->source)
            control->source->read(control);
        control->update();
    }
}

void ControlManagerClass::attach(Control *control, unsigned int slot)
{
    if (slot < SLOT_COUNT)
        control->source = &slots[slot];
    else
        control->source = 0;
    DI();
    if (control->source)
        control->source->read(control);
    control->previousButtons = control->buttons;
    control->previous = 0;
    control->next = first;
    if (first)
        first->previous = control;
    first = control;
    EI();
}

void ControlManagerClass::detach(Control *control)
{
    DI();
    if (control->next)
        control->next->previous = control->previous;
    if (control->previous)
        control->previous->next = control->next;
    else
        first = control->next;
    EI();
}

void ControlManagerClass::clearControls()
{
    first = 0;
}

int ControlManagerClass::getSlotState(unsigned int slot)
{
    if (slot < SLOT_COUNT)
        return slots[slot].state;
    return CONTROL_DISCONNECTED;
}

void destroyIdleControl()
{
    g_idleControl.Control::~Control();
}

void constructControlManager()
{
    new (&g_controllerManager) ControlManagerClass;
    new (&g_idleControl) Control;
}
