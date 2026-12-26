/* A literal of opening_image.cpp: the length of a frame, 1 / 60 rounded towards zero.
 * Section: .lit4 (0x002B2400..0x002B2404, 4 bytes)
 */

const float g_litSecondsPerFrame __attribute__((section(".lit4"), aligned(4))) = 0.016666666f;
