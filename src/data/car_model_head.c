/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0029B414..0x0029B418, 4 bytes)
 */

unsigned int g_carModelPadding __attribute__((section(".data"))) = 0;
