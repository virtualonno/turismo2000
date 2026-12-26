/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x00297404..0x00297408, 4 bytes)
 */

unsigned int g_courseLutPadding __attribute__((section(".data"))) = 0;
