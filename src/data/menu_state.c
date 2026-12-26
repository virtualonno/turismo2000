/* The movie on the menu's texture.
 * Section: .data (0x00269B48..0x00269B9C, 84 bytes)
 */

#include "menu_movie.h"

struct MenuMovie g_menuMovie
    __attribute__((section(".data"), aligned(8))) = { { 0 } };
