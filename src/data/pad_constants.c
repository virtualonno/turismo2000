/* The virtual table of the controller ports.
 * Section: .rodata (0x002AB7B0..0x002AB7D8, 40 bytes)
 */
#include "vtable.h"

extern char read__Q219ControlManagerClass6PSPortP7Control[];
extern char __tfQ219ControlManagerClass6PSPort[];

struct ControlPortConstants {
    char controlDevicePortName[24];
    struct VtableEntry portVtable[2];
};

const struct ControlPortConstants g_controlPortConstants
    __attribute__((section(".rodata"), aligned(16))) = {
    "17ControlDevicePort",
    {
        VTABLE_ENTRY(__tfQ219ControlManagerClass6PSPort),
        VTABLE_ENTRY(read__Q219ControlManagerClass6PSPortP7Control)
    }
};

__asm__(".globl _vt$Q219ControlManagerClass6PSPort\n_vt$Q219ControlManagerClass6PSPort = g_controlPortConstants + 24\n");
