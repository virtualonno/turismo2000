/* Copies of type names, which the common headers leave in each unit that includes them.
 * Section: .rodata (0x002AAB38..0x002AABA0, 104 bytes)
 */

struct PortTypeNames {
    char controlDevicePortNames[4][24];
    unsigned char padding[8];
};

const struct PortTypeNames g_portTypeNames __attribute__((section(".rodata"), aligned(8))) = {
    {
        "17ControlDevicePort",
        "17ControlDevicePort",
        "17ControlDevicePort",
        "17ControlDevicePort"
    }
};
