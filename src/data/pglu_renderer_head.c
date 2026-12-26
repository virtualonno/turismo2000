/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0029C62C..0x0029C630, 4 bytes)
 */

unsigned int g_pgluRendererPadding __attribute__((section(".data"))) = 0;
