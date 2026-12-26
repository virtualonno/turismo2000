/* The showroom of the menu and its lights. The positions are those of the two lights on the
 * car, then those of the same lights in its reflection.
 * Section: .data (0x002693B8..0x00269930, 1400 bytes)
 */

#include "menu_showroom.h"

struct MenuShowroom g_menuShowroom __attribute__((aligned(8))) = { { 0 } };
float g_menuShowroomAmbient[4] = { 0.3f, 0.3f, 0.3f, 1.0f };
float g_menuShowroomLightColor[4] = { 0.3f, 0.3f, 0.3f, 1.0f };
float g_menuShowroomKeyLight[4][4] = {
    { 1.0f, 1.0f, 0.0f, 1.0f },
    { -1.0f, 1.0f, 0.0f, 1.0f },
    { 1.0f, -1.0f, 0.0f, 1.0f },
    { -1.0f, -1.0f, 0.0f, 1.0f }
};

__asm__(".globl g_menuShowroomFillLight\ng_menuShowroomFillLight = g_menuShowroomKeyLight + 16\n");
__asm__(".globl g_menuReflectionKeyLight\ng_menuReflectionKeyLight = g_menuShowroomKeyLight + 32\n");
__asm__(".globl g_menuReflectionFillLight\ng_menuReflectionFillLight = g_menuShowroomKeyLight + 48\n");
