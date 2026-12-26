/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .sdata (0x002B2944..0x002B2948, 4 bytes)
 */

unsigned int g_smallDataPadding __attribute__((section(".sdata"))) = 0;
