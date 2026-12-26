/* Message of mpeg_dma.c about a slice that runs past the end of the picture.
 * Section: .rodata (0x002B02C0..0x002B02E8, 40 bytes)
 */

const char kMsgMpegTooManyMacroblocks[40] __attribute__((section(".rodata"), aligned(16))) =
    "Too many macroblocks in picture\n";
