/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0026C264..0x0026C268, 4 bytes)
 */

unsigned int g_raceStatePadding __attribute__((section(".data"))) = 0;
