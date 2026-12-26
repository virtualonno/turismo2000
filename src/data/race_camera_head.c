/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0026C88C..0x0026C890, 4 bytes)
 */

unsigned int g_raceCameraPadding __attribute__((section(".data"))) = 0;
