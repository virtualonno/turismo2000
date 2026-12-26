/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0026A63C..0x0026A640, 4 bytes)
 */

unsigned int g_menuUiPadding __attribute__((section(".data"))) = 0;
