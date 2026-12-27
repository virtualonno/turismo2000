/* PS2 libpad PSPort hardware polling, controller type/pressure detection, and actuator alignment. */
#include <eetypes.h>
#include <libpad.h>
#include "control.h"

enum { /* scePadGetState */
    PAD_DISCONNECTED = 0,
    PAD_FIND_CTP1 = 2,
    PAD_STABLE = 6
};

struct PadType {
    unsigned char id;           /* 0 ends the list */
    int mode, type;
};
static const PadType kPadTypes[] = {
    { 0x41, 4, 1 },
    { 0x73, 7, 2 },
    { 0x79, 9, 2 },
    { 0x53, 5, 2 },
    { 0x23, 2, 2 },
    { 0, -1, 1 }
};
static unsigned char g_padDmaBuffers[8][256] __attribute__((aligned(16)));

/* Opens the libpad port with its 16-byte aligned DMA buffer and resets ID and actuator count. */
int ControlManagerClass::PSPort::open()
{
    int result = scePadPortOpen(port, slot, (u_long128 *)g_padDmaBuffers[(port << 2) | slot]);
    id = 0;
    actuatorCount = -1;
    return result;
}

/* Reads pad report, classifies controller ID, enables pressure mode, aligns actuators, and drives motors. */
void ControlManagerClass::PSPort::update()
{
    if (scePadRead(port, slot, report) <= 0 || report[0]) {
        state = CONTROL_DISCONNECTED;
        if (scePadGetState(port, slot) == PAD_DISCONNECTED) {
            id = 0;
            actuatorCount = -1;
        }
        return;
    }
    int value = report[1];
    int newId = (short)value;
    state = CONTROL_CONNECTED;
    if (value != id) {
        unsigned char key = newId;
        const PadType *entry = kPadTypes;
        while (entry->id && key != entry->id)
            ++entry;
        int mode = entry->mode, type = entry->type;
        id = newId;
        this->type = type;
        this->mode = mode;
        pressure = mode == CONTROL_PRESSURE;
        if (!pressure && scePadInfoPressMode(port, slot) == 1)
            scePadEnterPressMode(port, slot);
    }
    int padState = scePadGetState(port, slot);
    if (padState == PAD_FIND_CTP1 || padState == PAD_STABLE) {
        int count = scePadInfoAct(port, slot, -1, 0);
        if (count > 0 && actuatorCount != count) {
            for (int i = 0; i < MOTOR_COUNT; ++i)
                alignment[i] = i < count ? i : 255;
            if (scePadSetActAlign(port, slot, alignment) == 1)
                actuatorCount = count;
            else
                actuatorCount = -1;
        }
    }
    if (actuatorCount > 0) {
        scePadSetActDirect(port, slot, motors);
        clearMotors();
    }
}

/* Copies port connection state, inverted digital buttons, and 16 analog channels into a Control. */
void ControlManagerClass::PSPort::read(Control *control)
{
    control->state = state;
    if (state == CONTROL_DISCONNECTED) {
        control->mode = control->type = -1;
        control->buttons = 0;
        unsigned char *last = &control->analog[ANALOG_COUNT - 1];
        for (int j = ANALOG_COUNT - 1; j >= 0; --j)
            *last-- = 0;
    } else if (state == CONTROL_CONNECTED) {
        int type = this->type, mode = this->mode;
        control->type = type;
        control->mode = mode;
        /* A pressed button reads as 0. */
        control->buttons = ((report[2] << 8) | report[3]) ^ 0xffff;
        for (int i = 0; i < ANALOG_COUNT; ++i)
            control->analog[i] = report[i + 4];
    }
}

/* Zeroes all MOTOR_COUNT pending motor vibration levels for this port. */
void ControlManagerClass::PSPort::clearMotors()
{
    unsigned char *motor = &motors[MOTOR_COUNT - 1];
    for (int i = MOTOR_COUNT - 1; i >= 0; --i)
        *motor-- = 0;
}
