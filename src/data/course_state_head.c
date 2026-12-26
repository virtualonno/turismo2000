/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0029A4D4..0x0029A4D8, 4 bytes)
 */

unsigned int g_courseStatePadding __attribute__((section(".data"))) = 0;
