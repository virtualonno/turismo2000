/* Colours of the six cars and the emission of brake lights that are off.
 * Section: .data (0x0029B418..0x0029B458, 64 bytes)
 */

int g_carColorCounts[6] __attribute__((aligned(8))) = { 5, 8, 5, 5, 7, 12 };
int g_carDefaultColors[6] = { 0, 5, 1, 3, 6, 9 };
float g_blackEmission[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
