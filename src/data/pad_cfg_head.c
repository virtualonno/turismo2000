/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0029AB0C..0x0029AB10, 4 bytes)
 */

unsigned int g_padConfigPadding __attribute__((section(".data"))) = 0;
