/* A copy of a type name, which the common headers leave in each unit that includes them. The
 * rest is padding.
 * Section: .rodata (0x002AACB0..0x002AACD0, 32 bytes)
 */

const char g_drivePortName[32]
    __attribute__((section(".rodata"), aligned(16))) = "17ControlDevicePort";
