/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x00266984..0x00266988, 4 bytes)
 */

unsigned int g_soundPathsPadding __attribute__((section(".data"))) = 0;
