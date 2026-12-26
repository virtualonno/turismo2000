/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0026AA8C..0x0026AA90, 4 bytes)
 */

unsigned int g_commandHandlersPadding __attribute__((section(".data"))) = 0;
