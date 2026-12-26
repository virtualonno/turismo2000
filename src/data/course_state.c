/* The mixer settings sent to the sound processor and the controller state.
 * Section: .data (0x0029A4D8..0x0029A784, 684 bytes)
 */
#include "spu2_remote.h"

struct SoundAndControllerData {
    unsigned char unused0[40];
    struct Spu2CommonAttributes commonAttributes;
    unsigned char controllerManager[552];
    unsigned char idleControl[52];
};

struct SoundAndControllerData g_soundAndControllerData
    __attribute__((section(".data"), aligned(8))) = { { 0 } };

__asm__(".globl g_soundCommonAttributes\ng_soundCommonAttributes = g_soundAndControllerData + 40\n");
__asm__(".globl g_controllerManager\ng_controllerManager = g_soundAndControllerData + 80\n");
__asm__(".globl g_idleControl\ng_idleControl = g_soundAndControllerData + 632\n");
