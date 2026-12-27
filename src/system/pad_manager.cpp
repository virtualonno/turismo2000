/* PS2 libpad ControlManagerClass initialization, slot polling, and Control linked-list management. */
#include <eekernel.h>
#include <libpad.h>
#include "control.h"

/* Initializes all controller slots, calls scePadInit, opens port slot 0s, and resets g_idleControl. */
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

/* Shuts down the Sony libpad subsystem via scePadEnd. */
void ControlManagerClass::shutdown()
{
    scePadEnd();
}

/* Polls primary controller ports and updates every attached Control in the linked list. */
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

/* Binds a Control to a pad slot, snapshots initial input under DI/EI, and links it at the list head. */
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

/* Unlinks a Control from the manager's doubly linked list under DI/EI. */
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

/* Returns the connection state of slot, or CONTROL_DISCONNECTED if out of range. */
int ControlManagerClass::getSlotState(unsigned int slot)
{
    if (slot < SLOT_COUNT)
        return slots[slot].state;
    return CONTROL_DISCONNECTED;
}

ControlManagerClass g_controllerManager;
Control g_idleControl;
