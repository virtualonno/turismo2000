/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x00269B44..0x00269B48, 4 bytes)
 */

unsigned int g_menuStatePadding __attribute__((section(".data"))) = 0;
