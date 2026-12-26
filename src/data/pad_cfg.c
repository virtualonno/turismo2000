/* The font of the game.
 * Section: .data (0x0029AB10..0x0029AB1C, 12 bytes)
 */
#include "game_font.h"

struct GameFont g_gameFont __attribute__((section(".data"), aligned(8))) = { 0, 0, 0 };
