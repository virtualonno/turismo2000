/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0026B4F4..0x0026B4F8, 4 bytes)
 */

unsigned int g_raceParamsPadding __attribute__((section(".data"))) = 0;
