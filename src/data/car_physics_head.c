/* Four zero bytes that bring the data of the next unit to a multiple of eight.
 * Section: .data (0x0028E104..0x0028E108, 4 bytes)
 */

unsigned int g_carPhysicsPadding __attribute__((section(".data"))) = 0;
