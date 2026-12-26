/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0028E8B4..0x0028E8B8, 4 bytes)
 */

unsigned int g_cameraParamsPadding __attribute__((section(".data"))) = 0;
