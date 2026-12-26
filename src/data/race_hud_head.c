/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0026DBCC..0x0026DBD0, 4 bytes)
 */

unsigned int g_raceHudPadding __attribute__((section(".data"))) = 0;
