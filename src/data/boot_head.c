/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x002667A4..0x002667A8, 4 bytes)
 */

unsigned int g_bootPadding __attribute__((section(".data"))) = 0;
