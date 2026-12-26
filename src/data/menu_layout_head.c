/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x002693B4..0x002693B8, 4 bytes)
 */

unsigned int g_menuLayoutPadding __attribute__((section(".data"))) = 0;
