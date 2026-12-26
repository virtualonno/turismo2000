/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x00269E44..0x00269E48, 4 bytes)
 */

unsigned int g_menuCallbacksPadding __attribute__((section(".data"))) = 0;
